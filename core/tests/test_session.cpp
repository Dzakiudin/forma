#include "framework.hpp"
#include "helpers.hpp"
#include "forma/injury.hpp"
#include "forma/mathematics.hpp"
#include "forma/recovery.hpp"
#include "forma/repetitions.hpp"
using namespace assist;

TEST(V12_repetition_table) {
    using K = RepCurve;
    NEAR(repetitions_mean(K::general, .90, P), 5, .5); NEAR(repetitions_mean(K::general, .70, P), 15, .5);
    NEAR(repetitions_mean(K::bench, .80, P), 8.8, .5); NEAR(repetitions_mean(K::bench, .70, P), 14.1, .5);
    NEAR(repetitions_mean(K::legpress, .80, P), 13.1, .5); NEAR(repetitions_mean(K::legpress, .70, P), 19.0, .5);
    NEAR(repetitions_mean(K::general, 1, P), 1, 1e-12);
    for (auto [f, target] : {std::pair{.80, 2.51}, {.60, 4.36}}) {   // spread in the synthetic population
        Random a(3, Stream::Measure); double s = 0, s2 = 0; const int n = 40000;
        for (int i = 0; i < n; ++i) { const double r = repetition_max(K::general, f, a.normal(0, 1), P); s += r; s2 += r * r; }
        const double sd = std::sqrt(s2 / n - s / n * s / n); std::printf("  V-12 SD in_ %.0f%% 1RM: %.2f\n", 100 * f, sd); NEAR(sd, target, .25);
    }
}
TEST(repetitions_fall_as_load_rises) {
    for (auto k : {RepCurve::general, RepCurve::bench, RepCurve::legpress}) for (double z : {-2.0, 0.0, 2.0}) {
        double length = 1e9;
        for (double f = .2; f <= 1; f += .005) { const double r = repetition_max(k, f, z, P); CHECK(r <= length + 1e-9 && r >= 1); length = r; }
        for (double r : {3.0, 8.0, 15.0}) NEAR(repetition_max(k, fraction_for_repetitions(k, r, z, P), z, P), r, 0.01);
    }
}
TEST(set_with_strange_loads) {  // Review focus 4
    const Character c = person(); SessionState s = begin_session(c);
    const double rm = one_rm_kg(c, Lift::squat, P);
    const auto weight = resolve_set(s, {Lift::squat, rm * 1.2, 5, 0}, 1, P); CHECK(weight.ok() && weight.value.repetitions == 0 && weight.value.muscular_failure && weight.value.effective_sets == 0);
    CHECK(resolve_set(s, {Lift::squat, 0, 10, 60}, 1, P).value.effective_sets == 0);
    CHECK(resolve_set(s, {Lift::squat, rm * .7, 0, 60}, 1, P).value.effective_sets == 0);
    CHECK(resolve_set(s, {Lift::squat, -5, 5, 60}, 1, P).error == Error::InvalidInput);
    CHECK(resolve_set(s, {Lift::squat, NAN, 5, 60}, 1, P).error == Error::InvalidInput);
    CHECK(resolve_set(s, {Lift::squat, 50, 5, 60}, 1.5, P).error == Error::InvalidInput);
    CHECK(resolve_set(s, {static_cast<Lift>(99), 50, 5, 60}, 1, P).error == Error::InvalidInput);
}
TEST(short_rest_lowers_repetitions) {
    const auto three = [](double ist) { const Character c = person(); SessionState s = begin_session(c); const double b = load_for(s, Lift::bench_press, 10, 0, P);
        int r = 0; for (int i = 0; i < 3; ++i) { const auto h = resolve_set(s, {Lift::bench_press, b, 30, ist}, 1, P).value; std::printf(" %d", h.repetitions); r = h.repetitions; } std::printf("  (rest %.0f s)\n", ist); return r; };
    const int short_ = three(45), enough = three(180); CHECK(short_ < enough); RANGE(enough, 7, 10);
}
TEST(muscle_roles_are_counted) {
    const Character c = person(); SessionState s = begin_session(c); const double b = load_for(s, Lift::bench_press, 8, 1, P);
    const auto h = resolve_set(s, {Lift::bench_press, b, 8, 0}, 1, P); CHECK(h.ok() && h.value.repetitions == 8); NEAR(h.value.reserve, 1, .3);
    const auto r = end_session(s, 10);
    NEAR(r.effective_sets[std::size_t(slot(Muscle::chest, 0))], 1, 1e-9); NEAR(r.effective_sets[std::size_t(slot(Muscle::side_deltoid, 1))], .5, 1e-9); NEAR(r.effective_sets[std::size_t(slot(Muscle::quadriceps, 0))], 0, 0);
}
TEST(quality_only_changes_repetitions) {
    const auto try_ = [](double q) { const Character c = person(); SessionState s = begin_session(c); const double b = load_for(s, Lift::row, 10, 0, P); return resolve_set(s, {Lift::row, b, 40, 0}, q, P).value; };
    const auto neat = try_(1), origin = try_(0); CHECK(origin.repetitions < neat.repetitions); NEAR(origin.effective_sets, neat.effective_sets, 1e-12);
}
TEST(failure_delays_recovery_one_to_two_days) {
    const auto days_to_recover = [](double failure_share) { Character c = person(); step_recovery(c, even_training(5, .75, failure_share, 60), 8, P); double t = 1; while (readiness_factor(c, Lift::squat, P) < .97) { step_recovery(c, {}, 8, P); ++t; } return t; };
    const double usual = days_to_recover(0), failed_always = days_to_recover(1); std::printf("  recovery: %.0f days never to failure, %.0f days always to failure\n", usual, failed_always);
    RANGE(usual, 1, 3); RANGE(failed_always - usual, 1, 2);
}
TEST(soreness_does_not_change_growth) {
    Character a = person(), b = person(); b.soreness.fill(1); b.pending_soreness.fill(1); run(a, 8, 10); run(b, 8, 10);
    CHECK(a.size == b.size); CHECK(one_rm_kg(a, Lift::squat, P) == one_rm_kg(b, Lift::squat, P));
}
TEST(soreness_fades_with_familiarity) {
    Character c = person(); double start = 0, end = 0;
    for (int i = 0; i < 70; ++i) { step_recovery(c, nth_session(std::uint64_t(i), 12), 8, P); if (i < 7) start = std::max(start, c.soreness[0]); if (i >= 63) end = std::max(end, c.soreness[0]); }
    CHECK(end < start * .5);
}
TEST(sleep_loss_matches_sources) {
    NEAR(1 - sleep_strength_factor(2, P), .0285, 1e-9); NEAR(1 - sleep_endurance_factor(2, P), .0555, 1e-9); NEAR(1 - sleep_synthesis_factor(8, P), .18, 1e-9);
    NEAR(sleep_strength_factor(0, P), 1, 0);
}
TEST(V10_vo2max_after_stopping) {
    Character c = person(75, .12, 180); c.vo2max_l = c.vo2_ref_l = c.vo2_base_l * 1.45; const double v0 = c.vo2max_l; double h21 = 0, h56 = 0, h84 = 0;
    for (int i = 1; i <= 400; ++i) { step_vo2max(c, P); const double x = 100 * (c.vo2max_l / v0 - 1); if (i == 21) h21 = x; if (i == 56) h56 = x; if (i == 84) h84 = x; }
    std::printf("  V-10 day 21 %.1f%%, day 56 %.1f%%, day 84 %.1f%%\n", h21, h56, h84);
    NEAR(h21, -7, 2); NEAR(h56, -16, 2); NEAR(h84, -16, 2); CHECK(c.vo2max_l >= c.vo2_base_l);
}
TEST(V14_injuries_per_1000_hours) {
    for (auto [load, a, b] : {std::tuple{.68, .24, 1.0}, {.90, 1.0, 4.4}}) {
        double hours = 0; int n = 0;
        for (Seed i = 0; i < 400; ++i) { Character c = person(80, .2, 178, Sex::male, i, false);
            for (int h = 0; h < 365 * 3; ++h) { DayInput d = eat(c, c.start_maintenance_kcal); d.training = nth_session(c.day, 12, load); const auto r = advance_day(c, d, P); hours += d.training.duration_minutes / 60; n += r.value.injured_slot >= 0 ? 1 : 0; } }
        std::printf("  V-14 load %.0f%%: %.2f injuries per 1,000 h (%d events, %.0f h)\n", 100 * load, 1000 * n / hours, n, hours); RANGE(1000 * n / hours, a, b);
    }
}
TEST(hr_max_by_age) { NEAR(hr_max(person(), P), 208 - .7 * 25, 1e-9); }
