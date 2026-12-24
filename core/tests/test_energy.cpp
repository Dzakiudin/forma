#include "framework.hpp"
#include <utility>
#include <limits>
#include "helpers.hpp"
#include "forma/scale.hpp"
using namespace assist;

/// Sedentary days at a fixed intake; returns tissue weight per day.
static std::vector<double> diet(Character c, double kcal, int day) {
    std::vector<double> w{tissue_weight_kg(c, P)};
    for (int i = 0; i < day; ++i) {
        EnergyInput m; m.intake_kcal = kcal; m.protein_g = 0.15 * kcal / 4;
        step_energy(c, m, P); ++c.day; w.push_back(tissue_weight_kg(c, P));
    }
    return w;
}

TEST(starting_weight_matches_request) {
    for (double w : {55.0, 80.0, 130.0}) { const auto c = person(w, 0.25); NEAR(body_weight_kg(c, P), w, 1e-9); NEAR(fat_share(c, P), 0.25, 1e-9); }
}
TEST(balance_closes) {  // energy in - out = energy stored, to 1e-9 MJ
    Character c = person();
    double max = 0;
    for (int i = 0; i < 400; ++i) {
        EnergyInput m; m.intake_kcal = 1200 + 9 * i; m.protein_g = 120; m.gross_exercise_kcal = i % 3 * 200.0;
        m.delta_muscle_kg = 0.004 * std::sin(i); m.delta_glycogen_kg = 0.05 * std::cos(i); m.training_share = (i % 5) / 4.0;
        const auto n = step_energy(c, m, P);
        const double save = P.rho_fat_mj_per_kg * n.delta_fat_kg + P.rho_glycogen_mj_per_kg * m.delta_glycogen_kg
            + P.rho_lean_mj_per_kg * (n.delta_lean_energy_kg + n.delta_lean_decay_kg + m.delta_muscle_kg);
        max = std::max(max, std::fabs((n.incoming - n.outgoing()) * kMjPerKcal - save));
    }
    RANGE(max, 0, 1e-9);
}
TEST(maintenance_keeps_weight) {
    const auto c = person(); const auto w = diet(c, c.start_maintenance_kcal, 365 * 3);
    NEAR(w.back(), w.front(), 0.05);
}
// V-01 and V-02 are defined for small changes, 100 kJ per day (END-02), in people of 80 kg and 100 kg.
struct Response { double kj_per_kg, half, near_full; };
static Response response(double weight, double fat, double kj) {
    const auto c = person(weight, fat); const auto w = diet(c, c.start_maintenance_kcal + kj / 1000 / kMjPerKcal, 365 * 25);
    const double total = w.back() - w.front(); int a = 0, b = 0;
    for (int i = 0; i < int(w.size()); ++i) { const double x = (w[std::size_t(i)] - w.front()) / total; if (!a && x >= .5) a = i; if (!b && x >= .95) b = i; }
    return {kj / total, a / 365., b / 365.};
}
TEST(V01_V02_small_permanent_changes) {
    double total = 0;
    for (auto [bw, f] : {std::pair{80.0, 0.20}, {100.0, 0.35}}) for (double direction : {-100.0, 100.0}) {
        const auto r = response(bw, f, direction); total += r.kj_per_kg / 4;
        std::printf("  V-01/V-02 %.0f kg %+.0f kJ/day: %.0f kJ/day per kg, half %.3f y, 95%% %.2f y\n", bw, direction, r.kj_per_kg, r.half, r.near_full);
        RANGE(r.kj_per_kg, 80, 120); RANGE(r.half, 0.6, 1.4); RANGE(r.near_full, 1.8, 4.2);
    }
    NEAR(total, 100, 15);
    const auto large = response(80, .2, -1000); std::printf("  note, outside the V-02 definition: -1000 kJ/day at 80 kg, half %.2f y\n", large.half);
}
TEST(V11_glycogen_moves_the_scale) {
    Character c = person(), d = c; d.glycogen_kg -= 0.4;
    NEAR(body_weight_kg(c, P) - body_weight_kg(d, P), 1.5, 0.15); NEAR(c.fat_kg, d.fat_kg, 0);
}
TEST(weight_cycling_does_not_add_lean_without_limit) {  // Review focus 3
    Character c = person(); const double l0 = c.lean_kg; double peak = 0;
    for (int cycle = 0; cycle < 10; ++cycle) for (int i = 0; i < 365; ++i) {
        EnergyInput m; m.intake_kcal = c.start_maintenance_kcal + (i < 182 ? 600 : -600); m.protein_g = 150; m.training_share = i < 182 ? 0 : 1;
        step_energy(c, m, P); ++c.day; peak = std::max(peak, c.lean_kg - l0);
    }
    RANGE(peak, 0, 6);
    for (int i = 0; i < 365 * 3; ++i) { EnergyInput m; m.intake_kcal = c.start_maintenance_kcal; m.protein_g = 100; step_energy(c, m, P); ++c.day; }
    NEAR(c.lean_kg, l0, 0.3);
}
TEST(appetite_dampens_weight_change) {
    Character c = person(); c.fat_kg -= 5;
    NEAR(intake_appetite_kcal(c, 0, P) - c.start_maintenance_kcal, 5 * P.appetite_kcal_per_kg, 1);
}
TEST(impossible_characters_are_rejected) {
    const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    const auto try_ = [](auto change) { CharacterSpec s; change(s); return create_character(s, P, 1); };
    CHECK(try_([](auto&) {}).ok());
    CHECK(try_([](auto& s) { s.age_years = 17.9; }).error == Error::AgeBelowLimit);
    for (double x : {nan, inf, -1.0, 0.0}) {
        CHECK(try_([&](auto& s) { s.weight_kg = x; }).error == Error::InvalidInput);
        CHECK(try_([&](auto& s) { s.height_cm = x; }).error == Error::InvalidInput);
        CHECK(try_([&](auto& s) { s.fat_share = x; }).error == Error::InvalidInput);
        CHECK(!try_([&](auto& s) { s.age_years = x; }).ok());
        CHECK(try_([&](auto& s) { s.activity = x; }).error == Error::InvalidInput);
    }
    CHECK(!try_([](auto& s) { s.weight_kg = 30; }).ok());
    CHECK(!try_([](auto& s) { s.weight_kg = 47; }).ok());        // BMI 15,3
    CHECK(!try_([](auto& s) { s.fat_share = 0.05; }).ok());
}
TEST(talent_varies_and_is_reproducible) {
    const auto a = person(80, .2, 178, Sex::male, 5, false), b = person(80, .2, 178, Sex::male, 5, false), c = person(80, .2, 178, Sex::male, 6, false);
    CHECK(hash_state(a) == hash_state(b)); CHECK(hash_state(a) != hash_state(c));
    CHECK(a.talent.muscle_response > 0 && a.talent.muscle_ceiling > 1);
}
TEST(sleep_loss_shifts_diet_results_even_without_training) {
    // SLP-03: 10 people, 14 days, dieting without training, 8.5 or 5.5 hours. Lean loss was 60% higher; the model deliberately uses a much smaller effect.
    const auto fade = [](double sleep, double set) { Character c = person(81, .30, 172); const double l0 = c.lean_kg, f0 = c.fat_kg;
        for (int i = 0; i < 14; ++i) { DayInput d = eat(c, c.start_maintenance_kcal - 700, 1.0); d.sleep_hours = sleep; d.training = nth_session(c.day, set); CHECK(advance_day_fast(c, d, P) == Error::None); }
        return std::pair{l0 - c.lean_kg, f0 - c.fat_kg}; };
    const auto enough = fade(8.5, 0), short_ = fade(5.5, 0);
    RANGE(short_.first / enough.first, 1.05, 1.60); CHECK(short_.second < enough.second);
    CHECK(fade(5.5, 10).first > fade(8.5, 10).first);
}
