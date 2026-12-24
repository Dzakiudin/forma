// Side views of every movement except the squat. Limb lengths are fixed; the joints in between follow from geometry.
#include <algorithm>
#include "forma/lift.hpp"
#include "forma/mathematics.hpp"
#include "forma/units.hpp"

namespace forma {
namespace {

struct Point { double x = 0, y = 0; };
double other_side(double sine) { return det_sqrt(std::max(0.0, 1 - sine * sine)); }
double length(double x, double y) { return det_sqrt(x * x + y * y); }

struct Limbs {
    double shank, thigh, trunk, reach, ankle;
    Limbs(const MoveInfo& m, const Frame& f, const Params& p) {
        const double h = f.height_cm / kCmPerM, arm = h * (p.lift_upper_arm_share + p.lift_forearm_share) * f.shape.arm;
        shank = h * p.lift_shank_share * f.shape.shank;
        thigh = h * p.lift_thigh_share * f.shape.thigh;
        trunk = h * p.lift_trunk_share * f.shape.back;
        reach = arm * other_side(h * (m.grip - p.lift_shoulder_half_share) / arm);      // the hands are wider than the shoulders
        ankle = h * p.lift_ankle_share;
    }
};

/// The joint between two segments: `first` from a, `second` from b, on the left of the way from a to b when side is 1.
Point between(Point a, Point b, double first, double second, double side) {
    const double dx = b.x - a.x, dy = b.y - a.y, d = std::max(kTolerance, length(dx, dy));
    const double along = d >= first + second ? d * first / (first + second) : (first * first - second * second + d * d) / (2 * d);
    const double off = d >= first + second ? 0 : side * det_sqrt(std::max(0.0, first * first - along * along));
    return {a.x + (dx * along - dy * off) / d, a.y + (dy * along + dx * off) / d};
}

void set_leg(Posture& a, Point ankle, Point knee, Point hip) {
    a.ankle_x = ankle.x; a.ankle_y = ankle.y;
    a.knee_x = knee.x; a.knee_y = knee.y;
    a.hip_x = hip.x; a.hip_y = hip.y;
    const double s = length(knee.x - ankle.x, knee.y - ankle.y), t = length(hip.x - knee.x, hip.y - knee.y);
    a.shin_sin = (knee.x - ankle.x) / s; a.shin_cos = (knee.y - ankle.y) / s;
    a.thigh_sin = (knee.x - hip.x) / t; a.thigh_cos = (hip.y - knee.y) / t;
}

void set_top(Posture& a, Point shoulder, Point hand) {
    a.shoulder_x = shoulder.x; a.shoulder_y = shoulder.y;
    a.bar_x = hand.x; a.bar_y = hand.y;
    const double t = length(shoulder.x - a.hip_x, shoulder.y - a.hip_y);
    a.trunk_sin = (shoulder.x - a.hip_x) / t; a.trunk_cos = (shoulder.y - a.hip_y) / t;
}

/// Joint loads of a standing lift, and the height of everything that has to stay balanced.
void set_loads(Posture& a, const Frame& f, double load_kg, const Params& p) {
    const double upper = f.weight_kg * p.lift_upper_mass, thighs = f.weight_kg * p.lift_thigh_mass, shanks = f.weight_kg * p.lift_shank_mass;
    const double upper_x = mix(a.hip_x, a.shoulder_x, p.lift_upper_centre), upper_y = mix(a.hip_y, a.shoulder_y, p.lift_upper_centre);
    const double thigh_x = mix(a.knee_x, a.hip_x, p.lift_thigh_centre), thigh_y = mix(a.knee_y, a.hip_y, p.lift_thigh_centre);
    a.hip_moment = kGravity * std::max(0.0, load_kg * (a.bar_x - a.hip_x) + upper * (upper_x - a.hip_x));
    a.knee_moment = kGravity * std::max(0.0, load_kg * (a.knee_x - a.bar_x) + upper * (a.knee_x - upper_x) + thighs * (a.knee_x - thigh_x));
    a.centre_y = (load_kg * a.bar_y + upper * upper_y + thighs * thigh_y + shanks * p.lift_shank_centre * a.knee_y) / (load_kg + upper + thighs + shanks);
}

/// The bar rises in front of the legs, the shins make way, the shoulders stay above it; the hip follows.
Posture deadlift(const Limbs& l, double near, double sway_m, const Params& p) {
    const double lean = kMove[static_cast<std::size_t>(Move::deadlift)].shin, floor = p.lift_plate_radius_m - l.ankle;
    const double stand = l.shank + l.thigh + l.trunk;
    const double top = stand - l.reach * other_side(p.lift_pull_bar_far_m / l.reach);
    Point bar{mix(p.lift_pull_bar_far_m, p.lift_pull_bar_near_m, near), mix(top, floor, near)};
    const double shin = lean * clamp(1 - (bar.y - floor) / (l.shank - floor), 0, 1);
    const Point knee{l.shank * shin, l.shank * other_side(shin)};
    const double ahead = mix(-p.lift_pull_bar_far_m, p.lift_pull_lead_m, near);
    const Point shoulder{bar.x + ahead, bar.y + l.reach * other_side(ahead / l.reach)};
    Posture a;
    set_leg(a, {}, knee, between(knee, shoulder, l.thigh, l.trunk, 1));
    set_top(a, shoulder, bar);
    for (double* x : {&a.knee_x, &a.hip_x, &a.shoulder_x, &a.bar_x}) *x += sway_m;
    return a;
}

}  // namespace

double body_share(Move m, const Frame& f, const Params& p) {
    const MoveInfo& i = kMove[static_cast<std::size_t>(m)];
    if (!i.moves_body) return 0;
    if (i.support == Support::hands) return 1;
    // Push-up: a straight body that turns about the toes; the hands are below the shoulders.
    const Limbs l(i, f, p);
    const double legs = l.shank + l.thigh, whole = legs + l.trunk;
    return (p.lift_shank_mass * p.lift_shank_centre * l.shank + p.lift_thigh_mass * (l.shank + p.lift_thigh_centre * l.thigh) + p.lift_upper_mass * (legs + p.lift_upper_centre * l.trunk)) / whole;
}

Posture move_posture(Move move, const Frame& f, double load_kg, double near, double sway_m, const Params& p) {
    if (move == Move::squat) return posture(f, load_kg, near, sway_m, p);
    const MoveInfo& m = kMove[static_cast<std::size_t>(move)];
    const Limbs l(m, f, p);
    const double h = f.height_cm / kCmPerM, n = clamp(near, 0, 1);
    Posture a;
    if (m.drive == Drive::back) {
        a = deadlift(l, n, sway_m, p);
        set_loads(a, f, load_kg, p);
        return a;
    }
    // Hands relative to the shoulders: bent at one end of the movement, straight at the other.
    const double straight = l.reach * other_side(m.far_x * h / l.reach);
    const Point hand{h * mix(m.far_x, m.near_x, n), mix(m.near_y < 0 ? -straight : straight, m.near_y * h, n)};
    const double trunk = mix(m.trunk_far, m.trunk_near, n);
    Point ankle, knee, hip, shoulder;
    if (m.support == Support::hands) {
        shoulder = {-hand.x, -hand.y};
        hip = {shoulder.x - l.trunk * trunk, shoulder.y - l.trunk * other_side(trunk)};
        knee = {hip.x + l.thigh * m.thigh, hip.y - l.thigh * other_side(m.thigh)};
        ankle = {knee.x - l.shank * m.shin, knee.y - l.shank * other_side(m.shin)};
    } else if (m.support == Support::floor) {
        const double whole = l.shank + l.thigh + l.trunk;
        ankle = {0, p.lift_toe_rise_m};
        const double rise = (p.lift_hand_rise_m - l.ankle - hand.y - ankle.y) / whole, flat = other_side(rise);
        knee = {flat * l.shank, ankle.y + rise * l.shank};
        hip = {flat * (l.shank + l.thigh), ankle.y + rise * (l.shank + l.thigh)};
        shoulder = {flat * whole, ankle.y + rise * whole};
    } else if (m.support == Support::bench) {
        knee = {0, l.shank};
        const double drop = p.lift_bench_height_m - l.ankle - l.shank;
        hip = {-l.thigh * other_side(drop / l.thigh), knee.y + drop};
        shoulder = {hip.x + l.trunk * trunk, hip.y + l.trunk * other_side(trunk)};
    } else {
        const double upright = m.shin > 0 ? 0 : p.lift_midfoot_m / (l.shank + l.thigh);
        knee = {l.shank * (m.shin + upright), l.shank * other_side(m.shin + upright)};
        hip = {knee.x - l.thigh * (m.thigh - upright), knee.y + l.thigh * other_side(m.thigh - upright)};
        shoulder = {hip.x + l.trunk * trunk, hip.y + l.trunk * other_side(trunk)};
    }
    const double sway = m.support == Support::feet ? sway_m : 0;
    for (Point* q : {&knee, &hip, &shoulder}) q->x += sway;
    set_leg(a, ankle, knee, hip);
    set_top(a, shoulder, {shoulder.x + hand.x, shoulder.y + hand.y});
    set_loads(a, f, load_kg, p);
    return a;
}

}  // namespace forma
