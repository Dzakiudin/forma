// The other movements: literature targets V-20 to V-24, geometry, and behaviour at the edges.
#include "framework.hpp"
#include "helpers.hpp"
#include "forma/lift.hpp"
#include "forma/mathematics.hpp"
#include "forma/repetitions.hpp"
#include "forma/strength.hpp"
using namespace assist;

namespace {
const MoveInfo& about(Move m) { return kMove[static_cast<std::size_t>(m)]; }
LiftSetup plan(Move m, double fraction, double possible = 1, Proportions b = {}) {
    LiftSetup u; u.move = m; u.frame = {176, 76, b}; u.one_rm_kg = 100; u.load_kg = 100 * fraction; u.possible_repetitions = possible; u.help_balance = u.help_brace = true; return u;
}
struct Trace { double peak = 0, peak_at = 0, slow = 9, slow_at = 0, second = 0; };
/// One full repetition, from wherever the movement starts, ending where it started.
bool repetition(LiftState& s, Trace* t = nullptr) {
    const int before = s.repetitions; const bool low = about(s.setup.move).starts_low;
    const auto down = [&] { for (int i = 0; i < 1500 && s.height_m > 0 && s.phase != LiftPhase::failed; ++i) step_lift(s, {.lower = 1}, P); };
    if (!low) down();
    bool first = true; double last = 0;
    for (int i = 0; i < 2400 && s.repetitions + s.shallow == before && s.phase != LiftPhase::failed; ++i) {
        step_lift(s, {.push = 1}, P);
        if (!t || s.repetitions != before) continue;
        const double at = s.height_m / s.range_m;
        if (first && s.speed < last) first = false;
        if (first) { t->peak = s.speed; t->peak_at = at; } else if (at < .85 && s.speed < t->slow) { t->slow = s.speed; t->slow_at = at; } else if (at > t->slow_at) t->second = std::max(t->second, s.speed);
        last = s.speed;
    }
    const bool done = s.repetitions > before;
    if (low) down();
    return done;
}
void speeds(const char* name, Move m, std::initializer_list<std::pair<double, double>> targets, double tolerance) {
    std::printf("  %s:", name);
    for (auto [f, target] : targets) {
        LiftState s = begin_lift(plan(m, f), P).value; CHECK(repetition(s));
        std::printf(" %.0f%% %.2f (%.2f)", 100 * f, s.log[0].mean_speed, target); NEAR(s.log[0].mean_speed, target, f < 1 ? tolerance : .10);      // known mismatch: true maxima are slower than in most studies
    }
    std::printf("\n");
}
double far(double ax, double ay, double bx, double by) { return std::hypot(ax - bx, ay - by); }
constexpr std::array kOthers{Move::deadlift, Move::bench_press, Move::overhead_press, Move::row, Move::pull_up, Move::push_up, Move::dip};
}  // namespace

TEST(V20_deadlift_speed) { speeds("V-20 deadlift", Move::deadlift, {{.4, 1.02}, {.5, .91}, {.6, .80}, {.7, .68}, {.8, .57}, {.9, .45}, {1, .24}}, .065); }      // STR-13, and STR-22 for the maximum (0.33 in STR-13)
TEST(V21_bench_press) {                    // STR-15, STR-16
    speeds("V-21 bench press", Move::bench_press, {{.4, 1.09}, {.5, .94}, {.6, .79}, {.7, .64}, {.8, .49}, {.9, .34}, {1, .19}}, .04);
    LiftState s = begin_lift(plan(Move::bench_press, 1), P).value; Trace t; CHECK(repetition(s, &t));
    std::printf("  first peak %.2f at %.0f%%, slowest %.2f at %.0f%%, second peak %.2f\n", t.peak, 100 * t.peak_at, t.slow, 100 * t.slow_at, t.second);
    NEAR(t.peak, .284, .06); NEAR(t.peak_at, .10, .06); NEAR(t.slow, .095, .06); NEAR(t.slow_at, .50, .10); NEAR(t.second, .283, .08);
}
TEST(V22_overhead_press) {                 // STR-17
    speeds("V-22 overhead press", Move::overhead_press, {{.4, 1.15}, {.5, .98}, {.6, .82}, {.7, .66}, {.8, .50}, {.9, .35}, {.95, .27}, {1, .19}}, .04);
    LiftState s = begin_lift(plan(Move::overhead_press, 1), P).value; Trace t; CHECK(repetition(s, &t));
    std::printf("  first peak %.2f at %.0f%%, slowest %.2f at %.0f%%, second peak %.2f\n", t.peak, 100 * t.peak_at, t.slow, 100 * t.slow_at, t.second);
    NEAR(t.peak, .39, .08); NEAR(t.slow_at, .461, .08); NEAR(t.slow, .11, .08); NEAR(t.second, .46, .08);
}
TEST(V23_row_and_pull_up) {                // STR-18, STR-19
    speeds("V-23 row", Move::row, {{.4, 1.20}, {.5, 1.08}, {.6, .95}, {.7, .83}, {.8, .70}, {.9, .58}, {1, .46}}, .05);
    speeds("V-23 pull-up", Move::pull_up, {{1, .20}}, .05);
}
TEST(V24_dip_range_and_push_up_load) {     // STR-21, STR-20
    LiftSetup u = plan(Move::dip, 0, 20); u.frame = {172, 87.2, {}}; u.body_kg = 87.2; u.one_rm_kg = 87.2 / .55;
    const LiftState s = begin_lift(u, P).value; const double hands = body_share(Move::push_up, u.frame, P);
    std::printf("  dip range %.2f m (study 0.35), push-up load on the hands %.0f%% of body weight\n", s.range_m, 100 * hands);
    NEAR(s.range_m, .352, .068); RANGE(hands, .55, .80); CHECK(body_share(Move::pull_up, u.frame, P) == 1 && body_share(Move::deadlift, u.frame, P) == 0);
}
TEST(bones_keep_their_length_in_every_movement) {
    for (Move m : kOthers) for (double height : {150.0, 176.0, 200.0}) for (const Proportions& b : {Proportions{}, Proportions{1.08, .97, .95, 1.04}, Proportions{.92, 1.04, 1.06, .96}}) {
        const Frame f{height, 76, b}; const double h = height / 100, reach = h * (P.lift_upper_arm_share + P.lift_forearm_share) * b.arm; double before = 0;
        for (int i = 0; i <= 60; ++i) {
            const Posture a = move_posture(m, f, 80, i / 60.0, 0, P);
            NEAR(far(a.ankle_x, a.ankle_y, a.knee_x, a.knee_y), h * P.lift_shank_share * b.shank, .004); NEAR(far(a.knee_x, a.knee_y, a.hip_x, a.hip_y), h * P.lift_thigh_share * b.thigh, .004);
            NEAR(far(a.hip_x, a.hip_y, a.shoulder_x, a.shoulder_y), h * P.lift_trunk_share * b.back, .004); CHECK(far(a.shoulder_x, a.shoulder_y, a.bar_x, a.bar_y) <= reach + .001);
            const double y = about(m).moves_body ? a.shoulder_y : a.bar_y; if (i > 0) CHECK(std::abs(y - before) < .03); before = y;
        }
    }
}
TEST(postures_make_sense) {
    const Frame f{178, 80, {}};
    const Posture floor = move_posture(Move::deadlift, f, 140, 1, 0, P), up = move_posture(Move::deadlift, f, 140, 0, 0, P);
    NEAR(floor.bar_y + 1.78 * P.lift_ankle_share, P.lift_plate_radius_m, 1e-9); CHECK(floor.hip_y > floor.knee_y && floor.hip_y < floor.shoulder_y); CHECK(up.trunk_cos > .99 && up.thigh_cos > .97);
    std::printf("  deadlift: trunk leans %.0f degrees on the floor, bar travels %.2f m\n", std::asin(floor.trunk_sin) * 57.29578, up.bar_y - floor.bar_y);
    CHECK(floor.hip_moment > 1.5 * up.hip_moment);
    const Posture chest = move_posture(Move::bench_press, f, 80, 1, 0, P); CHECK(chest.trunk_sin < -.99 && chest.bar_y > chest.shoulder_y && chest.knee_y > chest.ankle_y);
    const Posture row = move_posture(Move::row, f, 80, 0, 0, P); CHECK(row.bar_y + 1.78 * P.lift_ankle_share > P.lift_plate_radius_m);
    const Posture low = move_posture(Move::push_up, f, 0, 1, 0, P); CHECK(low.shoulder_y > low.bar_y && low.trunk_sin > .98);
    const Posture chin = move_posture(Move::pull_up, f, 0, 1, 0, P); CHECK(chin.shoulder_y < 0 && chin.shoulder_y > -.2);
}
TEST(sets_end_where_the_repetition_table_says_in_every_movement) {
    for (Move m : kOthers) for (double f : {.95, .85, .75}) {
        const double can = repetition_max(kLift[static_cast<std::size_t>(about(m).lift)].curve, f, 0, P); LiftState s = begin_lift(plan(m, f, can), P).value; double first = 0;
        while (repetition(s)) if (s.repetitions == 1) first = s.log[0].mean_speed;
        if (s.repetitions != static_cast<int>(can + 1e-9)) std::printf("  %s %.0f%%: %d repetitions, table %.2f, shallow %d\n", about(m).name, 100 * f, s.repetitions, can, s.shallow);
        CHECK(s.repetitions == static_cast<int>(can + 1e-9)); if (s.repetitions > 2) CHECK(s.log[static_cast<std::size_t>(s.repetitions - 1)].mean_speed < first);
        CHECK(s.limit == (m == Move::deadlift ? LiftLimit::hips : LiftLimit::arms));
    }
}
TEST(deadlift_starts_on_the_floor) {
    LiftState s = begin_lift(plan(Move::deadlift, 1.1), P).value; CHECK(s.height_m == 0 && s.phase == LiftPhase::standing);
    for (int i = 0; i < 240; ++i) step_lift(s, {.lower = 1}, P);
    CHECK(s.phase == LiftPhase::standing);
    CHECK(!repetition(s) && s.phase == LiftPhase::failed && s.repetitions == 0); CHECK(s.limit == LiftLimit::hips);
    LiftSetup u = plan(Move::deadlift, .8, 6); u.help_balance = false; u.seed = 3; s = begin_lift(u, P).value;
    for (int i = 0; i < 1200; ++i) step_lift(s, {}, P);
    CHECK(s.sway_m == 0);
}
TEST(half_a_pull_up_does_not_count) {
    LiftState s = begin_lift(plan(Move::pull_up, .7, 12), P).value; CHECK(repetition(s));
    for (int i = 0; i < 900 && s.repetitions < 2; ++i) step_lift(s, {.push = 1}, P);
    while (s.height_m > s.range_m / 2) step_lift(s, {.lower = 1}, P);
    for (int i = 0; i < 900 && s.shallow == 0; ++i) step_lift(s, {.push = 1}, P);
    CHECK(s.shallow == 1 && s.repetitions == 2);
}
TEST(every_movement_counts_in_the_session) {
    for (Move m : kOthers) {
        Character strong = person(76, .16); run(strong, 104, 16); for (const Character& c : {person(), strong}) { SessionState a = begin_session(c); const LiftSetup first = lift_setup(a, {}, 0, 0, 3, P, m);
        const double load = std::max(0.0, first.one_rm_kg * .8 - first.body_kg); LiftSetup u = lift_setup(a, {}, load, 0, 3, P, m); u.help_balance = u.help_brace = true;
        auto made = begin_lift(u, P); CHECK(made.ok()); LiftState s = made.value; while (repetition(s)) {}
        const auto r = finish_lift(a, s, 0, P);
        std::printf("  %s: body %.0f kg, best single %.0f kg in all, %d repetitions with %.0f kg\n", about(m).name, u.body_kg, u.one_rm_kg, s.repetitions, load);
        if (r.value.repetitions != s.repetitions) std::printf("    session says %d of possible %.2f, error %s\n", r.value.repetitions, u.possible_repetitions, r.field);
        if (u.body_kg > u.one_rm_kg) { CHECK(r.ok() && s.repetitions == 0 && r.value.repetitions == 0 && r.value.muscular_failure); continue; }      // too weak for the own body
        CHECK(r.ok() && r.value.repetitions == s.repetitions && r.value.effective_sets > 0); NEAR(r.value.fraction_1rm, (load + u.body_kg) / u.one_rm_kg, 1e-9);
    } }
}
TEST(wild_input_in_every_movement) {
    Random a(9, Stream::Scenario); LiftSetup bad = plan(Move::dip, 0); CHECK(begin_lift(bad, P).error == Error::InvalidInput); bad.load_kg = 50; bad.move = static_cast<Move>(99); CHECK(begin_lift(bad, P).error == Error::InvalidInput);
    for (int n = 0; n < 210; ++n) {
        LiftSetup u = plan(kOthers[static_cast<std::size_t>(n) % kOthers.size()], .3 + a.uniform(), 1 + 20 * a.uniform(), {.9 + .2 * a.uniform(), .9 + .2 * a.uniform(), .9 + .2 * a.uniform(), .9 + .2 * a.uniform()});
        u.frame.height_cm = 145 + 60 * a.uniform(); u.help_balance = a.uniform() < .5; u.help_brace = false; u.seed = static_cast<Seed>(n); LiftState s = begin_lift(u, P).value; LiftInput in;
        for (int i = 0; i < 1800; ++i) {
            if (i % 30 == 0) in = {a.uniform() * 3 - 1, a.uniform() * 3 - 1, a.uniform() * 4 - 2, a.uniform() < .5, false};
            step_lift(s, in, P); const Posture q = lift_posture(s, P);
            if (!(std::isfinite(s.speed) && std::isfinite(s.sway_m) && std::isfinite(s.effort) && std::isfinite(q.bar_y) && std::isfinite(q.hip_x) && s.height_m >= 0 && s.height_m <= s.range_m)) { std::printf("  %s h %.3f of %.3f speed %.3f sway %.3f effort %.3f bar %.3f hip %.3f\n", about(u.move).name, s.height_m, s.range_m, s.speed, s.sway_m, s.effort, q.bar_y, q.hip_x); const bool possible = false; CHECK(possible); return; }
        }
    }
}
