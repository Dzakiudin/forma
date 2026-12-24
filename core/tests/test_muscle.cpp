#include "framework.hpp"
#include "helpers.hpp"
using namespace assist;

static double percent_size(const Character& c) { return 100 * (c.size[0] - 1); }

TEST(equilibrium_never_falls_as_volume_rises) {
    double length = 0;
    for (double v = 0; v <= 400; v += 0.5) { const double x = equilibrium_size(v, 1.35, P); CHECK(x >= length && x <= 1.35); length = x; }
    NEAR(equilibrium_size(0, 1.35, P), 1, 1e-15);
}
TEST(extreme_volume_stays_below_the_ceiling) {  // Review focus 5
    Character c = person(); run(c, 52 * 5, 200);
    RANGE(c.size[0], 1.2, c.talent.muscle_ceiling);
}
TEST(frequency_gives_no_bonus) {
    const auto try_ = [](int pattern) {
        Character c = person();
        for (int i = 0; i < 12 * 7; ++i) {
            const auto h = c.day % 7; DayInput d = eat(c, c.start_maintenance_kcal);
            if (pattern == 1 ? h == 0 : (h == 0 || h == 2 || h == 4)) d.training = even_training(pattern == 1 ? 12 : 4, .75, 0, 0);
            advance_day_fast(c, d, P);
        }
        return percent_size(c);
    };
    NEAR(try_(1), try_(3), 0.2);
}
TEST(V03_volume_slope) {
    const auto up = [](double v) { Character c = person(); run(c, 12, v); return percent_size(c); };
    const double k = (up(12) - up(5)) / 7;
    std::printf("  V-03 %.2f percentage points per set\n", k); NEAR(k, 0.37, 0.05);
}
TEST(V04_whole_body_muscle_gain) {
    Character c = person(); run(c, 12, 6);
    std::printf("  V-04 +%.2f kg muscle (starting muscle %.1f kg)\n", trained_muscle_kg(c), c.start_muscle_kg); RANGE(trained_muscle_kg(c), 1.30, 1.76);
}
TEST(V06_minimal_dose_strength) {
    Character c = person(); const double start = one_rm_kg(c, Lift::bench_press, P); double th1 = 0;
    for (int m = 1; m <= 312; ++m) {
        for (int h = 0; h < 7; ++h) { DayInput d = eat(c, intake_appetite_kcal(c, 0, P)); if (h == 0) d.training = even_training(1, .8, 1, 20); advance_day_fast(c, d, P); }
        if (m == 52) th1 = 100 * (one_rm_kg(c, Lift::bench_press, P) / start - 1);
    }
    const double th6 = 100 * (one_rm_kg(c, Lift::bench_press, P) / start - 1);
    std::printf("  V-06 year 1 +%.0f%%, year 6 +%.0f%%\n", th1, th6); RANGE(th1, 30, 50); RANGE(th6, 50, 60);
}
TEST(V08_ten_week_break) {
    Character a = person(), b = person();
    run(a, 10, 12); const double a10 = percent_size(a); run(a, 5, 12); const double a15 = percent_size(a); run(a, 5, 12);
    run(b, 10, 12); run(b, 10, 0); const double b20 = percent_size(b); run(b, 5, 12); const double b25 = percent_size(b); run(b, 5, 12);
    std::printf("  V-08 with break +%.1f%%, without +%.1f%%; first 5 weeks +%.1f vs +%.1f points\n", percent_size(b), percent_size(a), b25 - b20, a15 - a10);
    NEAR(percent_size(a), percent_size(b), 1.0); CHECK(b25 - b20 > a15 - a10);
}
TEST(two_weeks_off_is_no_disaster) {
    Character c = person(); run(c, 52, 12); const double m = c.size[0], s = one_rm_kg(c, Lift::squat, P); run(c, 2, 0);
    RANGE(c.size[0] / m, 0.985, 1); RANGE(one_rm_kg(c, Lift::squat, P) / s, 0.95, 1);
}
TEST(men_and_women_grow_alike) {
    Character a = person(), b = person(62, .28, 164, Sex::female); run(a, 26, 10); run(b, 26, 10);
    NEAR(percent_size(a), percent_size(b), 0.1);
}
TEST(set_factors_are_plausible) {
    NEAR(reserve_factor(0, P), 1, 0); NEAR(reserve_factor(2, P), 1, 0); CHECK(reserve_factor(5, P) < 1 && reserve_factor(50, P) == 0);
    NEAR(rest_factor(60, P), .86, 1e-12); NEAR(rest_factor(180, P), 1, 0);
    NEAR(load_factor(.35, P), 1, 0); NEAR(load_factor(.05, P), 0, 0); NEAR(protein_factor(2.4, P), 1, 0); CHECK(protein_factor(.8, P) < 1);
}
TEST(heavy_loads_raise_1rm_faster) {
    const auto try_ = [](double load) { Character c = person(); for (int i = 0; i < 84; ++i) { DayInput d = eat(c, c.start_maintenance_kcal); d.training = nth_session(c.day, 6, load); advance_day_fast(c, d, P); } return c; };
    const Character weight = try_(.85), light = try_(.4);
    CHECK(one_rm_kg(weight, Lift::squat, P) > one_rm_kg(light, Lift::squat, P)); NEAR(weight.size[0], light.size[0], 1e-9);
}
