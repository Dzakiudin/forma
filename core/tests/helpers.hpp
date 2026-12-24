// Shared test tools: average people and uniform training weeks.
#pragma once
#include "forma/day.hpp"
#include "forma/hypertrophy.hpp"
#include "forma/strength.hpp"

namespace assist {
using namespace forma;
inline const Params P{};

inline Character person(double weight = 80, double fat = 0.20, double height = 178, Sex k = Sex::male, Seed b = 1, bool mean = true) {
    CharacterSpec s; s.sex = k; s.weight_kg = weight; s.fat_share = fat; s.height_cm = height; s.average_talent = mean;
    return create_character(s, P, b).value;
}
/// Eats exactly `kcal`, enough protein, normal carbohydrate.
inline DayInput eat(const Character& c, double kcal, double protein_per_kg = 1.8) {
    DayInput d; const double w = body_weight_kg(c, P);
    d.intake_kcal = kcal; d.protein_g = protein_per_kg * w; d.carb_g = P.carb_normal_g_per_kg * w; d.sleep_hours = P.sleep_need_hours;
    if (d.protein_g * 4 + d.carb_g * 4 > kcal) d.carb_g = std::max(0.0, (kcal - d.protein_g * 4) / 4);
    return d;
}
/// Three sessions a week that add up to `set` effective sets per muscle.
inline TrainingSummary nth_session(std::uint64_t day, double set, double load = 0.75) {
    const auto h = day % 7;
    return (h == 0 || h == 2 || h == 4) && set > 0 ? even_training(set / 3, load, 0.3, 60) : TrainingSummary{};
}
/// Runs `weeks` weeks at a given volume, eating by appetite plus an offset.
inline void run(Character& c, int week, double set, double offset_kcal = 0, double protein = 1.8) {
    for (int i = 0; i < week * 7; ++i) {
        const auto lat = nth_session(c.day, set);
        const double ex = gross_exercise_kcal(c, P.met_lifting, lat.duration_minutes, P);
        DayInput d = eat(c, intake_appetite_kcal(c, ex, P) + offset_kcal, protein);
        d.training = lat;
        if (advance_day_fast(c, d, P) != Error::None) { std::printf("  error on day %llu\n", static_cast<unsigned long long>(c.day)); return; }
    }
}
}  // namespace assist
