// One movement: difficulty from joint loads or an arm curve, movement from what strength is left. Postures of the other lifts: move.cpp.
#include "forma/lift.hpp"
#include <algorithm>
#include <cmath>
#include "forma/mathematics.hpp"
#include "forma/repetitions.hpp"
#include "forma/units.hpp"

namespace forma {
namespace {

const MoveInfo& info(Move m) { return kMove[static_cast<std::size_t>(m)]; }
/// The squat keeps its fitted numbers in the parameters; the other movements bring their own.
struct Rule { double max_speed, bounce, margin, braking; bool low, feet; };
Rule rule(Move m, const Params& p) {
    if (m == Move::squat) return {p.lift_max_speed, p.lift_bounce_share, p.lift_margin, p.lift_top_braking, false, true};
    const MoveInfo& a = info(m);
    return {a.max_speed, a.bounce, a.margin, a.braking, a.starts_low, a.support == Support::feet};
}

double other_side(double sine) { return det_sqrt(std::max(0.0, 1 - sine * sine)); }

/// Joint load relative to hip strength 1; the harder joint decides.
double demand(const Posture& a, const Params& p) { return std::max(a.hip_moment, a.knee_moment / p.lift_knee_strength); }

/// Leg and back lifts are as hard as their joint loads. Arms get one curve over the height of the movement.
double difficulty(const LiftSetup& u, const Posture& a, double height_share, const Params& p) {
    const MoveInfo& m = info(u.move);
    if (m.drive != Drive::arms) return demand(a, p);
    const bool above = height_share > m.hard_at;
    const double away = above ? (height_share - m.hard_at) / (1 - m.hard_at) : (m.hard_at - height_share) / m.hard_at;
    return (u.load_kg + u.body_kg) * kGravity * (1 - (1 - (above ? m.end : m.start)) * away * away);
}

/// How bent the arms are at a depth: a pull brings hands and shoulders together at the top, a press at the bottom.
double nearness(Move m, double depth) {
    const bool pull = info(m).drive == Drive::arms && (info(m).near_y > 0) == info(m).moves_body;
    return pull ? 1 - depth : depth;
}
Posture pose(const LiftSetup& u, double load_kg, double depth, double sway_m, const Params& p) {
    return u.move == Move::squat ? posture(u.frame, load_kg, depth, sway_m, p) : move_posture(u.move, u.frame, load_kg, nearness(u.move, depth), sway_m, p);
}
double moving_height(Move m, const Posture& a) { return info(m).moves_body ? a.shoulder_y : a.bar_y; }

double depth_at(int i) { return static_cast<double>(i) / (kDepthPoints - 1); }

LiftState loaded(const LiftSetup& setup, double load_kg, const Params& p) {
    LiftState s;
    s.setup = setup;
    s.setup.load_kg = load_kg;
    const auto height = [&](double depth) { return moving_height(setup.move, pose(setup, load_kg, depth, 0, p)); };
    const double lowest = height(1);
    for (int i = 0; i < kDepthPoints; ++i) s.table[static_cast<std::size_t>(i)] = height(depth_at(i)) - lowest;
    s.range_m = s.height_m = s.table[0];
    if (rule(setup.move, p).low) {
        s.height_m = 0;
        s.since_turn = kThousand;      // nothing to bounce off before the first repetition
    }
    return s;
}

/// Smallest hip strength that completes one clean repetition: down, straight back up, full effort.
double needed_strength(const LiftSetup& setup, double load_kg, const Params& p) {
    LiftState start = loaded(setup, load_kg, p);
    start.trial = start.setup.help_balance = start.setup.help_brace = true;
    start.setup.possible_repetitions = 1;
    start.phase = LiftPhase::rising;
    start.height_m = 0;
    double low = 0, high = 0;
    for (int i = 0; i < kDepthPoints; ++i) {
        const Posture a = pose(setup, load_kg, depth_at(i), 0, p);
        high = std::max(high, 2 * difficulty(start.setup, a, start.table[static_cast<std::size_t>(i)] / start.range_m, p));
    }
    for (int i = 0; i < kLiftBisectSteps; ++i) {
        LiftState s = start;
        s.hip_strength = (low + high) / 2;
        while (s.repetitions + s.shallow == 0 && s.phase != LiftPhase::failed) step_lift(s, {1, 0, 0, true, false}, p);
        (s.phase == LiftPhase::failed ? low : high) = s.hip_strength;
    }
    return high;
}

/// Strength left after a number of repetitions: the last possible one is as hard as a single maximum.
double strength_after(const LiftState& s, const Params& p) {
    const double last = s.setup.possible_repetitions - 1, done = s.repetitions + s.shallow;
    double left = 1 - p.lift_hold_loss * s.held_seconds;
    if (last > 0) left -= (1 - s.load_ratio) * std::min(1.0, done / last);
    const double beyond = done + 1 - std::floor(s.setup.possible_repetitions + kTolerance);
    return std::max(0.0, left - p.lift_beyond_loss * std::max(0.0, beyond));
}

void fail(LiftState& s, LiftLimit why) {
    s.phase = LiftPhase::failed;
    s.limit = why;
    s.speed = 0;
}

void step_balance(LiftState& s, const LiftInput& in, double centre_m, const Params& p) {
    const double omega = det_sqrt(kGravity / centre_m), keep = det_exp(-kLiftStep / p.lift_sway_tau_seconds);
    // With balance help the feet stay quiet, so nobody loses strength by using it.
    s.drift = s.setup.help_balance ? 0 : keep * s.drift + det_sqrt(1 - keep * keep) * s.random.normal(0, p.lift_sway_m);
    const double ahead = s.sway_m + s.sway_speed / omega;      // extrapolated centre of mass
    const double reflex = s.setup.help_balance ? p.lift_reflex_helped : p.lift_reflex;
    // Leaning back needs the pressure point in front of the body, so the player's wish enters with a minus sign.
    s.pressure_m = clamp(reflex * ahead - clamp(in.steer, -1, 1) * p.lift_steer_m + s.drift, -p.lift_heel_m, p.lift_toe_m);
    s.sway_speed += omega * omega * (s.sway_m - s.pressure_m) * kLiftStep;
    s.sway_m += s.sway_speed * kLiftStep;
    s.current.sway_m = std::max(s.current.sway_m, std::abs(s.sway_m));
    if (ahead > p.lift_toe_m || ahead < -p.lift_heel_m) fail(s, LiftLimit::balance);
}

void finish_repetition(LiftState& s, const Params& p) {
    s.current.mean_speed = s.current.seconds > 0 ? s.range_m / s.current.seconds : 0;
    const auto i = static_cast<std::size_t>(s.repetitions + s.shallow);
    if (i < s.log.size()) s.log[i] = s.current;
    (s.current.deep ? s.repetitions : s.shallow) += 1;
    s.current = {};
    s.phase = rule(s.setup.move, p).low ? LiftPhase::lowering : LiftPhase::standing;
    s.height_m = s.range_m;
    s.speed = 0;
    s.held_seconds = 0;
}

}  // namespace

Posture posture(const Frame& f, double load_kg, double depth, double sway_m, const Params& p) {
    const double h = f.height_cm / kCmPerM, w = f.weight_kg;
    const double shank = h * p.lift_shank_share * f.shape.shank, thigh = h * p.lift_thigh_share * f.shape.thigh, back = h * p.lift_back_share * f.shape.back;
    const double upper = w * p.lift_upper_mass, thighs = w * p.lift_thigh_mass, shanks = w * p.lift_shank_mass;
    const double q = clamp(depth, 0, 1), middle = p.lift_midfoot_m + sway_m;
    Posture a;
    // Standing, the whole body leans slightly so that the weight is over the middle of the foot.
    const double upright = p.lift_midfoot_m / (shank + thigh);
    a.shin_sin = mix(upright, p.lift_shin_lean, q);
    a.shin_cos = other_side(a.shin_sin);
    a.thigh_cos = mix(1, p.lift_thigh_bottom, q);
    a.thigh_sin = other_side(a.thigh_cos) - upright * (1 - q);
    const double length = det_sqrt(a.thigh_sin * a.thigh_sin + a.thigh_cos * a.thigh_cos);
    a.thigh_sin /= length;
    a.thigh_cos /= length;
    a.knee_x = shank * a.shin_sin;
    a.knee_y = shank * a.shin_cos;
    a.hip_x = a.knee_x - thigh * a.thigh_sin;
    a.hip_y = a.knee_y + thigh * a.thigh_cos;
    const double thigh_x = mix(a.knee_x, a.hip_x, p.lift_thigh_centre), shank_x = p.lift_shank_centre * a.knee_x;
    // The trunk leans exactly as far as balance requires.
    const double lever = load_kg * back + upper * back * p.lift_upper_centre;
    const double needed = (load_kg + upper + thighs + shanks) * middle - shanks * shank_x - thighs * thigh_x - (load_kg + upper) * a.hip_x;
    a.trunk_sin = clamp(needed / lever, -1, 1);
    a.trunk_cos = other_side(a.trunk_sin);
    a.bar_x = a.hip_x + back * a.trunk_sin;
    a.bar_y = a.hip_y + back * a.trunk_cos;
    a.hip_moment = kGravity * lever * std::max(0.0, a.trunk_sin);
    const double upper_x = a.hip_x + back * p.lift_upper_centre * a.trunk_sin;
    a.knee_moment = kGravity * std::max(0.0, load_kg * (a.knee_x - a.bar_x) + upper * (a.knee_x - upper_x) + thighs * (a.knee_x - thigh_x));
    const double thigh_y = mix(a.knee_y, a.hip_y, p.lift_thigh_centre), upper_y = a.hip_y + back * p.lift_upper_centre * a.trunk_cos;
    a.centre_y = (load_kg * a.bar_y + upper * upper_y + thighs * thigh_y + shanks * p.lift_shank_centre * a.knee_y) / (load_kg + upper + thighs + shanks);
    return a;
}

Result<LiftState> begin_lift(const LiftSetup& setup, const Params& p) {
    const auto wrong = [](const char* b) { return failed<LiftState>(Error::InvalidInput, b); };
    const auto inside = [](double x, double a, double b) { return x >= a && x <= b; };      // false for NaN
    const Proportions& b = setup.frame.shape;
    if (!inside(setup.frame.height_cm, kLiftHeightMin, kLiftHeightMax)) return wrong("height_cm");
    if (!inside(setup.frame.weight_kg, kLiftWeightMin, kLiftWeightMax)) return wrong("weight_kg");
    for (double x : {b.thigh, b.shank, b.back, b.arm}) if (!inside(x, kLiftShapeMin, kLiftShapeMax)) return wrong("shape");
    if (static_cast<int>(setup.move) < 0 || static_cast<int>(setup.move) >= kMoveCount) return wrong("move");
    if (!inside(setup.load_kg, 0, kThousand)) return wrong("load_kg");
    if (!inside(setup.body_kg, 0, kLiftWeightMax) || setup.load_kg + setup.body_kg <= 0) return wrong("body_kg");
    if (!inside(setup.one_rm_kg, 1, kThousand)) return wrong("one_rm_kg");
    if (!inside(setup.possible_repetitions, 1, kThousand)) return wrong("possible_repetitions");
    LiftState s = loaded(setup, setup.load_kg, p);
    const Rule r = rule(setup.move, p);
    LiftSetup heaviest = setup;
    // The best single is the same body with more, or less, than its own weight to move.
    if (setup.body_kg > 0) heaviest.body_kg = 0;
    const double best = needed_strength(heaviest, setup.one_rm_kg, p);
    s.hip_strength = best * (1 + r.margin);
    s.load_ratio = std::min(1.0, needed_strength(setup, setup.load_kg, p) / best);
    s.random = Random(setup.seed, Stream::Measure);
    if (!r.feet) s.setup.help_balance = s.setup.help_brace = true;      // lying and hanging need neither
    s.brace = s.setup.help_brace ? 1 : 0;
    return {s, Error::None, ""};
}

double lift_depth(const LiftState& s) {
    std::size_t i = 1;
    while (i + 1 < s.table.size() && s.table[i] > s.height_m) ++i;
    const double part = clamp((s.table[i - 1] - s.height_m) / (s.table[i - 1] - s.table[i]), 0, 1);
    return (static_cast<double>(i - 1) + part) / (kDepthPoints - 1);
}

Posture lift_posture(const LiftState& s, const Params& p) { return pose(s.setup, s.setup.load_kg, lift_depth(s), s.sway_m, p); }

void step_lift(LiftState& s, const LiftInput& in, const Params& p) {
    if (s.phase == LiftPhase::failed) return;
    s.seconds += kLiftStep;
    if (in.stop) return fail(s, LiftLimit::stopped);
    const Rule r = rule(s.setup.move, p);
    const double push = clamp(in.push, 0, 1), lower = push > 0 ? 0 : clamp(in.lower, 0, 1);

    if (s.setup.help_brace) s.brace = 1;
    else if (in.brace) s.brace = std::min(1.0, s.brace + kLiftStep / p.lift_brace_time_seconds);
    else s.brace = std::max(0.0, s.brace - kLiftStep / p.lift_brace_time_seconds);
    // Breathing in deeply under load is not possible, so a brace can only be renewed while standing.
    if (!s.setup.help_brace && s.phase != LiftPhase::standing) s.brace = std::min(s.brace, std::max(0.0, 1 - s.current.seconds / p.lift_brace_leak_seconds));

    const Posture a = lift_posture(s, p);
    s.strength = strength_after(s, p);
    const double available = s.hip_strength * s.strength * (1 - p.lift_brace_loss * (1 - s.brace));
    const double hard = difficulty(s.setup, a, s.height_m / s.range_m, p);
    s.effort = hard < available * kThousand ? hard / available : kThousand;      // nothing left after a very long hold
    // Before the bar leaves the floor or the shoulders there is nothing to balance.
    if (!s.trial && r.feet && !(r.low && s.phase == LiftPhase::standing)) step_balance(s, in, a.centre_y, p);
    if (s.phase == LiftPhase::failed) return;

    if (s.phase == LiftPhase::standing) {
        s.since_turn += r.low ? kLiftStep : 0;
        if ((r.low ? push : lower) <= 0) return;
        s.phase = LiftPhase::lowering;
        s.current = {};
        s.current.brace = s.brace;
    }
    if (s.phase == LiftPhase::lowering && push > 0) {
        s.phase = LiftPhase::rising;
        s.current.seconds = 0;
        s.current.slowest_speed = kThousand;
        s.highest_m = s.height_m;
        s.stalled_seconds = 0;
        s.harder = LiftLimit::thighs;
        if (info(s.setup.move).drive == Drive::arms) s.harder = LiftLimit::arms;
        else if (r.low) {      // the bar may never leave the floor
            const Posture first = lift_posture(s, p);
            s.harder = first.hip_moment >= first.knee_moment / p.lift_knee_strength ? LiftLimit::hips : LiftLimit::thighs;
        }
    } else if (s.phase == LiftPhase::rising && lower > 0) {
        s.phase = LiftPhase::lowering;
    }
    s.current.seconds += kLiftStep;
    s.current.brace = std::min(s.current.brace, s.brace);

    if (s.phase == LiftPhase::lowering) {
        // Muscles can lower more than they can lift, so lowering simply follows the wish.
        const double wish = s.height_m > 0 ? -lower * p.lift_lower_speed : 0;
        s.speed += (wish - s.speed) * (1 - det_exp(-kLiftStep / p.lift_push_time_seconds));
        if (lower <= 0 || s.height_m <= 0) s.held_seconds += kLiftStep;
        // The extra force after turning around fades while the bar rests.
        s.since_turn = s.speed < -p.lift_lower_speed / 2 ? 0 : s.since_turn + kLiftStep;
        if (r.low && s.height_m <= 0) {      // back on the floor, the shoulders or straight arms
            s.phase = LiftPhase::standing;
            s.held_seconds = 0;
        }
    } else {
        s.since_turn += kLiftStep;
        const double bounce = 1 + r.bounce * det_exp(-s.since_turn / p.lift_bounce_tau_seconds);
        const double force = push * bounce / s.effort * (1 - std::max(0.0, s.speed) / r.max_speed);
        const double left = std::max(0.0, s.range_m - s.height_m);
        const double brake = (det_sqrt(2 * r.braking * kGravity * left) - s.speed) / kLiftStep;
        s.speed += clamp(std::min(kGravity * (force - 1), brake), -kGravity, kThousand) * kLiftStep;
        // A bar that is too heavy sinks slowly: the lifter still resists it.
        s.speed = std::max(s.speed, -p.lift_lower_speed / 2);
        // A bar can tremble in place, so only a new highest point counts as progress.
        if (s.height_m > s.highest_m + kLiftProgress) {
            s.highest_m = s.height_m;
            s.stalled_seconds = 0;
            if (s.harder != LiftLimit::arms) s.harder = a.hip_moment >= a.knee_moment / p.lift_knee_strength ? LiftLimit::hips : LiftLimit::thighs;
        } else {
            s.stalled_seconds += push > 0 ? kLiftStep : 0;
        }
    }
    s.current.deep = s.current.deep || (s.setup.move == Move::squat ? a.hip_y < a.knee_y : s.height_m <= p.lift_turn_tolerance_m);
    s.height_m = clamp(s.height_m + s.speed * kLiftStep, 0, s.range_m);
    if (s.height_m <= 0) s.speed = std::max(0.0, s.speed);

    if (s.phase != LiftPhase::rising) return;
    if (s.since_turn > p.lift_bounce_tau_seconds && !(r.low && s.height_m < s.range_m * p.lift_brace_loss) && s.height_m < s.range_m * (1 - p.lift_brace_loss) && s.speed < s.current.slowest_speed) {
        s.current.slowest_speed = s.speed;
        s.current.slowest_height_m = s.height_m;
    }
    if (s.stalled_seconds > p.lift_stall_seconds) fail(s, s.harder);
    else if (s.height_m >= s.range_m - kLiftTopTolerance) finish_repetition(s, p);
}

double lift_quality(const LiftState& s, const Params& p) {
    double total = 0, count = 0;
    for (int i = 0; i < std::min(kRepetitionLog, s.repetitions + s.shallow); ++i) {
        const RepetitionLog& r = s.log[static_cast<std::size_t>(i)];
        if (!r.deep) continue;
        const double balance = s.setup.help_balance ? 1 : 1 - ramp(r.sway_m, p.lift_neat_sway_m, p.lift_rough_sway_m);
        total += mix(s.setup.help_brace ? 1 : r.brace, balance, p.lift_quality_balance);
        count += 1;
    }
    return count > 0 ? total / count : 1;
}

LiftSetup lift_setup(const SessionState& session, const Proportions& shape, double load_kg, double rest_seconds, Seed seed, const Params& p, Move move) {
    SessionState now = session;
    if (now.any_set) for (double& x : now.acute_fatigue) x *= det_exp(-rest_seconds / p.acute_fatigue_tau_seconds);
    LiftSetup u;
    u.frame = {now.character.height_cm, body_weight_kg(now.character, p), shape};
    u.load_kg = load_kg;
    u.move = move;
    u.body_kg = body_share(move, u.frame, p) * u.frame.weight_kg;
    u.one_rm_kg = capacity_now_kg(now, info(move).lift, p) * info(move).strength;
    const double fraction = (load_kg + u.body_kg) / u.one_rm_kg;
    u.possible_repetitions = fraction >= 1 ? 1 : std::max(1.0, repetition_max(kLift[static_cast<std::size_t>(info(move).lift)].curve, std::max(kSmallestLoad, fraction), now.character.talent.repetitions_z, p));
    u.seed = seed;
    return u;
}

Result<SetResult> finish_lift(SessionState& session, const LiftState& s, double rest_seconds, const Params& p) {
    const bool out_of_strength = s.limit == LiftLimit::hips || s.limit == LiftLimit::thighs || s.limit == LiftLimit::arms;
    // One more than was done tells the session that the set ended because strength ran out.
    const int target = s.repetitions + (out_of_strength ? 1 : 0);
    // The session counts the load for the lift whose strength was used, without the body weight it adds itself.
    const MoveInfo& m = info(s.setup.move);
    const double load = (s.setup.load_kg + s.setup.body_kg) / m.strength - kLift[static_cast<std::size_t>(m.lift)].body_share * body_weight_kg(session.character, p);
    return resolve_set(session, {m.lift, std::max(0.0, load), target, rest_seconds}, lift_quality(s, p), p);
}

}  // namespace forma
