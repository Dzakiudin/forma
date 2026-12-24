// Population-level targets: V-05, V-07, V-09, V-15, V-16.
#include "framework.hpp"
#include <algorithm>
#include <thread>
#include "helpers.hpp"
#include "forma/scenario.hpp"
using namespace assist;

static int threads() { return std::max(1, static_cast<int>(std::thread::hardware_concurrency()) / 2); }

/// Adults of common build for one sex, with varying talent.
static CharacterSpec random_person(Seed b, Sex k, double fat, double fat_sd, double age_a, double age_b) {
    Random a(b, Stream::Scenario, 1); CharacterSpec s; s.sex = k; const bool male = k == Sex::male;
    s.height_cm = std::clamp(a.normal(male ? 177 : 164, 6.5), 150.0, 205.0); s.fat_share = std::clamp(a.normal(fat, fat_sd), male ? .08 : .15, .45);
    const double m = s.height_cm / 100, ffmi_start = std::clamp(a.normal(male ? 19 : 15.5, 1.2), male ? 16. : 13., male ? 22. : 18.);
    s.weight_kg = ffmi_start * m * m / (1 - s.fat_share); s.age_years = age_a + (age_b - age_a) * a.uniform(); return s;
}
static double size_mean(const Character& c) { return 1 + trained_muscle_kg(c) / c.start_muscle_kg; }

struct Diet { double lean, fat; };
static Diet diet_and_training(Character c, int week, double set, double deficit, double protein) {
    const double l0 = c.lean_kg, f0 = c.fat_kg;
    for (int i = 0; i < week * 7; ++i) {
        const auto lat = nth_session(c.day, set); const double ex = gross_exercise_kcal(c, P.met_lifting, lat.duration_minutes, P) * (1 - P.exercise_compensation);
        DayInput d = eat(c, c.start_maintenance_kcal + ex - deficit, protein); d.training = lat; CHECK(advance_day_fast(c, d, P) == Error::None);
    }
    return {c.lean_kg - l0, c.fat_kg - f0};
}
TEST(V05_500_kcal_deficit_cancels_lean_gain) {
    // Similar to NUT-02 participants: BMI 32.7, mostly women, about 16 weeks, full body. Protein was not reported; 1.0 g/kg is an assumption.
    const auto participants = person(88, .43, 164, Sex::female); const auto r = diet_and_training(participants, 16, 7, 500, 1.0);
    std::printf("  V-05 like the participants: lean %+.2f kg, fat %+.2f kg; without a deficit lean %+.2f kg\n", r.lean, r.fat, diet_and_training(participants, 16, 7, 0, 1.0).lean);
    RANGE(r.lean, -0.3, 0.3); CHECK(r.fat < -2);
    const double male_80 = diet_and_training(person(80, .20), 12, 10, 500, 1.6).lean, male_92 = diet_and_training(person(92, .28), 12, 10, 500, 1.6).lean;
    RANGE(male_80, -0.3, 0.3); LOG(male_92, -0.3, 0.3);
    const auto athlete = person(72, .17, 176); const double athlete_slow_cut = 100 * diet_and_training(athlete, 9, 10, 550, 1.6).lean / athlete.lean_kg;
    LOG(athlete_slow_cut, 1.1, 3.1);   // NUT-03: +2,1%
}
TEST(V07_response_spread) {  // 24 weeks, 7 effective sets, then measured with an imperfect device
    Scenario s; s.day_count = 24 * 7; s.spec = [](Seed b) { return random_person(b, b & 1 ? Sex::male : Sex::female, b & 1 ? .22 : .31, .05, 19, 78); };
    s.day = [](const Character& c, std::uint64_t h, const Params& p) { DayInput d = ordinary_day(c, 0, p); d.training = nth_session(h, 7); return d; };
    const auto r = run_scenario(s, 4000, 7, P, threads()); CHECK(r.error_count() == 0);
    const auto actual = [](const RunResult& j) { return 100 * (size_mean(j.end) - 1); };
    const auto observed = [](const RunResult& j) { return measured_muscle_percent(j.end, P); };
    int down = 0, truly_declined = 0; for (const auto& j : r.run) { down += observed(j) <= 0; truly_declined += actual(j) <= 0; }
    std::printf("  V-07 true %.1f +/- %.1f%%, observed %.1f +/- %.1f%%; seem not to improve %.0f%%, truly do not improve %.0f%%\n", r.mean(actual), r.sd(actual), r.mean(observed), r.sd(observed), down / 40., truly_declined / 40.);
    NEAR(r.sd(observed), 6.1, 1);
    const double observed_mean = r.mean(observed); LOG(observed_mean, 3.8, 5.8);   // the main text does not give the participants' set count; a third were measured with DXA
}
/// Five or eight years of serious training: 12 sets per muscle, 80% load, eating by appetite + 100 kcal.
static Scenario training_serious(Sex k, int year) {
    Scenario s; s.day_count = 365 * year; s.spec = [k](Seed b) { return random_person(b, k, k == Sex::male ? .17 : .26, .03, 19, 30); };
    s.day = [](const Character& c, std::uint64_t h, const Params& p) { DayInput d = ordinary_day(c, gross_exercise_kcal(c, p.met_lifting, 180 / 7., p) * (1 - p.exercise_compensation) + 100, p); d.training = nth_session(h, 12, .8); return d; };
    return s;
}
TEST(V09_ffmi_after_eight_years) {
    const auto r = run_scenario(training_serious(Sex::male, 8), 600, 9, P, threads()); CHECK(r.error_count() == 0);
    const auto x = [](const RunResult& j) { return ffmi(j.end, P); };
    std::printf("  V-09 FFMI start %.1f, end %.1f (P5 %.1f, P95 %.1f, highest %.1f)\n", r.mean([](const RunResult& j) { return ffmi(j.start, P); }), r.mean(x), r.percentile(x, .05), r.percentile(x, .95), r.percentile(x, 1));
    RANGE(r.mean(x), 21, 25); RANGE(r.percentile(x, .95), 21, 26);
}
TEST(V15_three_lift_total_after_five_years) {  // STR-02: quartiles for men 4.57-7.19 and women 3.17-5.35
    for (auto [k, a, b] : {std::tuple{Sex::male, 4.57, 7.19}, {Sex::female, 3.17, 5.35}}) {
        const auto r = run_scenario(training_serious(k, 5), 600, 15, P, threads()); CHECK(r.error_count() == 0);
        const auto x = [](const RunResult& j) { const auto& c = j.end; return (one_rm_kg(c, Lift::squat, P) + one_rm_kg(c, Lift::bench_press, P) + one_rm_kg(c, Lift::deadlift, P)) / body_weight_kg(c, P); };
        std::printf("  V-15 %s: total/weight %.2f (P10 %.2f, P90 %.2f)\n", k == Sex::male ? "male" : "female", r.mean(x), r.percentile(x, .1), r.percentile(x, .9)); RANGE(r.mean(x), a, b); const double weakest_tenth = r.percentile(x, .1); LOG(weakest_tenth, a, b);
    }
}
TEST(V16_vo2max_rises_with_training) {
    const auto up = [](int week, auto plan) { double t = 0; for (auto k : {Sex::male, Sex::female}) { Character c = k == Sex::male ? person(82, .24, 177, k) : person(68, .33, 164, k); const double v0 = c.vo2max_l;
            for (int h = 0; h < week * 7; ++h) { DayInput d = ordinary_day(c, 0, P); if (h % 7 == 0 || h % 7 == 2 || h % 7 == 4) d.cardio = plan(double(h) / (week * 7)); advance_day_fast(c, d, P); } t += (c.vo2max_l - v0) / 2; } return t; };
    const double heritage = up(20, [](double x) { const double y = std::min(1., x / .7); return Cardio{30 + 20 * y, .55 + .20 * y}; });
    const double interval = up(10, [](double) { return Cardio{25, .95}; });
    std::printf("  V-16 20 steady weeks: %+.2f L/min; 10 interval weeks: %+.2f L/min\n", heritage, interval); NEAR(heritage, .40, .10); RANGE(interval, .43, .60);
}
