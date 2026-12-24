// The squat in motion: literature targets V-17 to V-19 and behaviour at the edges.
#include "framework.hpp"
#include "helpers.hpp"
#include "lift_fingerprint.hpp"
#include "forma/lift.hpp"
#include "forma/mathematics.hpp"
#include "forma/repetitions.hpp"
using namespace assist;

namespace {
struct Trace { double peak = 0, peak_at = 0, slow = 9, slow_at = 0, second = 0, lean_bottom = 0, lean_slow = 0, seconds = 0; };
LiftSetup plan(double height, double weight, double rm, double load, double possible = 1, Proportions b = {}) {
    LiftSetup u; u.frame = {height, weight, b}; u.one_rm_kg = rm; u.load_kg = load; u.possible_repetitions = possible; u.help_balance = u.help_brace = true; return u;
}
double lean(const Posture& a) { return std::asin(a.trunk_sin) * 57.29578; }
/// Lowers to the bottom, then pushes as hard as possible.
bool repetition(LiftState& s, Trace* t = nullptr) {
    const int before = s.repetitions;
    for (int i = 0; i < 120 * 10 && s.height_m > 0 && s.phase != LiftPhase::failed; ++i) step_lift(s, {.lower = 1}, P);
    if (t) t->lean_bottom = lean(lift_posture(s, P));
    for (int i = 0; i < 120 * 15 && s.repetitions == before && s.phase != LiftPhase::failed; ++i) {
        step_lift(s, {.push = 1}, P);
        if (!t || s.repetitions != before) continue;
        t->seconds += kLiftStep;
        if (s.height_m < .15) { if (s.speed > t->peak) { t->peak = s.speed; t->peak_at = s.height_m; } }
        else if (s.height_m < .42) { if (s.speed < t->slow) { t->slow = s.speed; t->slow_at = s.height_m; t->lean_slow = lean(lift_posture(s, P)); } }
        else t->second = std::max(t->second, s.speed);
    }
    return s.repetitions > before;
}
}  // namespace

TEST(V17_bar_speed_at_each_load) {        // STR-10
    for (auto [f, target] : {std::pair{.40, 1.19}, {.50, 1.08}, {.60, .95}, {.70, .82}, {.80, .67}, {.90, .50}, {.95, .42}, {1.0, .32}}) {
        LiftState s = begin_lift(plan(177.1, 74.6, 107, 107 * f, 1), P).value;
        CHECK(repetition(s));
        std::printf("  V-17 %3.0f%% 1RM: %.2f m/s (study %.2f)\n", 100 * f, s.log[0].mean_speed, target); NEAR(s.log[0].mean_speed, target, .04);
    }
}
TEST(V18_sticking_zone) {                 // STR-11: third repetition of a three-repetition maximum
    LiftState s = begin_lift(plan(172, 70.8, 90.3 / .93, 90.3, 3), P).value; Trace t;
    CHECK(repetition(s)); CHECK(repetition(s)); CHECK(repetition(s, &t));
    std::printf("  V-18 first peak %.2f m/s at %.2f m, slowest %.2f at %.2f m, second peak %.2f, %.1f s, lean %.0f -> %.0f degrees\n", t.peak, t.peak_at, t.slow, t.slow_at, t.second, t.seconds, t.lean_bottom, t.lean_slow);
    NEAR(t.peak, .34, .07); NEAR(t.peak_at, .06, .03); NEAR(t.slow_at, .24, .06); NEAR(t.second, .82, .21); NEAR(t.slow, .11, .06); NEAR(t.seconds, 2.8, .92);
    NEAR(t.lean_slow - t.lean_bottom, 7.8, 3);
    CHECK(!repetition(s)); CHECK(s.phase == LiftPhase::failed && s.limit == LiftLimit::hips);
}
TEST(V19_set_ends_where_the_repetition_table_says) {
    for (double f : {.95, .9, .85, .8, .75, .7}) for (double z : {-1.5, 0.0, 1.5}) {
        const double can = repetition_max(RepCurve::general, f, z, P);
        LiftState s = begin_lift(plan(178, 80, 120, 120 * f, can), P).value; double first = 0;
        while (repetition(s)) if (s.repetitions == 1) first = s.log[0].mean_speed;
        CHECK(s.repetitions == static_cast<int>(can + 1e-9)); if (s.repetitions > 2) CHECK(s.log[static_cast<std::size_t>(s.repetitions - 1)].mean_speed < first * .8);
    }
}
TEST(body_proportions_change_the_lift) {
    const auto look = [](Proportions b) { LiftState s = begin_lift(plan(177, 75, 120, 132, 1, b), P).value; double most = 0; const double range = s.range_m; repetition(s);
        for (int i = 0; i < kDepthPoints; ++i) most = std::max(most, lean(posture(s.setup.frame, 120, i / 60.0, 0, P)));
        std::printf("  thigh %.2f: most lean %.0f degrees, the %s give out at %.2f m, bar travel %.2f m\n", b.thigh, most, s.limit == LiftLimit::hips ? "hips" : "thighs", s.highest_m, range); return std::array{most, static_cast<double>(s.limit), range}; };
    const auto small = look({.92, 1.04, 1.06}), medium = look({}), large = look({1.08, .97, .95});
    CHECK(small[0] < medium[0] - 4 && medium[0] < large[0] - 4); CHECK(small[2] < medium[2] && medium[2] < large[2]);
    CHECK(small[1] == static_cast<double>(LiftLimit::thighs) && large[1] == static_cast<double>(LiftLimit::hips));
}
TEST(too_heavy_too_high_and_stopped) {
    LiftState s = begin_lift(plan(178, 80, 120, 130, 1), P).value; CHECK(!repetition(s) && s.phase == LiftPhase::failed && s.repetitions == 0);
    s = begin_lift(plan(178, 80, 120, 80, 12), P).value;
    while (lift_depth(s) < .6) step_lift(s, {.lower = 1}, P);
    for (int i = 0; i < 600 && s.shallow == 0; ++i) step_lift(s, {.push = 1}, P);
    CHECK(s.shallow == 1 && s.repetitions == 0 && s.phase == LiftPhase::standing);
    step_lift(s, {.stop = true}, P); CHECK(s.limit == LiftLimit::stopped); const double t = s.seconds; step_lift(s, {.push = 1}, P); CHECK(s.seconds == t);
}
TEST(pausing_and_a_loose_trunk_cost_strength) {
    const auto speed = [](double pause, bool brace) { LiftSetup u = plan(178, 80, 120, 96, 8); u.help_brace = brace; LiftState s = begin_lift(u, P).value;
        for (int i = 0; i < 400 && s.height_m > 0; ++i) step_lift(s, {.lower = 1}, P);
        for (int i = 0; i < pause * 120; ++i) step_lift(s, {}, P);
        repetition(s); return s.log[0].mean_speed; };
    CHECK(speed(1.5, true) < speed(0, true)); CHECK(speed(0, false) < speed(0, true) - .01);
}
TEST(balance_needs_the_player_or_help) {
    const auto stand = [](bool help, double steer) { LiftSetup u = plan(178, 80, 120, 90, 8); u.help_balance = help; u.seed = 7; LiftState s = begin_lift(u, P).value; double most = 0;
        for (int i = 0; i < 120 * 60 && s.phase != LiftPhase::failed; ++i) { step_lift(s, {.steer = steer >= 0 ? steer : clamp(-(s.sway_m + .3 * s.sway_speed) * 40, -1, 1)}, P); most = std::max(most, std::abs(s.sway_m)); }
        std::printf("  standing, help %d: %.0f s, most sway %.1f cm\n", help, s.seconds, most * 100); return s; };
    CHECK(stand(true, 0).phase == LiftPhase::standing); CHECK(stand(false, -1).phase == LiftPhase::standing); const auto s = stand(false, 1); CHECK(s.limit == LiftLimit::balance);
    double alone = 0; for (Seed b = 1; b <= 40; ++b) { LiftSetup u = plan(178, 80, 120, 90, 8); u.help_balance = false; u.seed = b; LiftState k = begin_lift(u, P).value; for (int i = 0; i < 120 * 60 && k.phase != LiftPhase::failed; ++i) step_lift(k, {}, P); alone += k.seconds / 40; }
    std::printf("  without any help or input: falls after %.0f s on average\n", alone); RANGE(alone, 5, 45);
}
TEST(wrong_and_wild_input) {
    CHECK(begin_lift(plan(NAN, 80, 100, 50), P).error == Error::InvalidInput); CHECK(begin_lift(plan(178, 80, 0, 50), P).error == Error::InvalidInput); CHECK(begin_lift(plan(178, 80, 100, -1), P).error == Error::InvalidInput);
    CHECK(begin_lift(plan(178, 80, 100, 50, 1, {2, 1, 1}), P).error == Error::InvalidInput);
    Random a(5, Stream::Scenario);
    for (int n = 0; n < 300; ++n) {
        LiftSetup u = plan(150 + 50 * a.uniform(), 45 + 120 * a.uniform(), 30 + 250 * a.uniform(), 0, 1 + 20 * a.uniform(), {.9 + .2 * a.uniform(), .9 + .2 * a.uniform(), .9 + .2 * a.uniform()});
        u.load_kg = u.one_rm_kg * 1.2 * a.uniform(); u.help_balance = a.uniform() < .5; u.help_brace = false; u.seed = static_cast<Seed>(n);
        LiftState s = begin_lift(u, P).value; LiftInput in;
        for (int i = 0; i < 120 * 20; ++i) {
            if (i % 30 == 0) in = {a.uniform() * 3 - 1, a.uniform() * 3 - 1, a.uniform() * 4 - 2, a.uniform() < .5, false};
            step_lift(s, in, P);
            const Posture q = lift_posture(s, P);
            if (!(std::isfinite(s.speed) && std::isfinite(s.sway_m) && std::isfinite(s.effort) && std::isfinite(q.bar_y) && s.height_m >= 0 && s.height_m <= s.range_m && s.strength >= 0)) { const bool possible = false; CHECK(possible); return; }
        }
    }
}
TEST(same_seed_same_lift_and_same_session) {
    const Character c = person(); SessionState a = begin_session(c), b = begin_session(c); const double load = load_for(a, Lift::squat, 5, 0, P);
    LiftSetup u = lift_setup(a, {}, load, 0, 3, P); u.help_balance = u.help_brace = true; LiftState s = begin_lift(u, P).value; while (repetition(s)) {}
    const auto played = finish_lift(a, s, 0, P), automatic = resolve_set(b, {Lift::squat, load, s.repetitions + 1, 0}, 1, P);
    CHECK(played.ok() && s.repetitions == played.value.repetitions); CHECK(played.value.effective_sets == automatic.value.effective_sets && a.summary.effective_sets == b.summary.effective_sets);
    LiftState x = begin_lift(u, P).value, y = x; for (int i = 0; i < 700; ++i) { const LiftInput in{.push = i > 300 ? 1.0 : 0.0, .lower = 1, .steer = .1, .brace = true}; step_lift(x, in, P); step_lift(y, in, P); }
    CHECK(x.height_m == y.height_m && x.sway_m == y.sway_m);
}
TEST(same_result_on_every_compiler) {
    const auto x = lift_fingerprint(P); std::printf("  lift fingerprint %016llx\n", static_cast<unsigned long long>(x)); CHECK(x == kLiftFingerprint);
}
