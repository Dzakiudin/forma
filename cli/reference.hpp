// Random people and behaviour for mass tests, plus result fingerprints that must match on every platform.
#pragma once
#include <algorithm>
#include <cstring>
#include "forma/day.hpp"

namespace ref {
using namespace forma;

/// Random people from common to rare: thin, heavy, young, old, short, tall.
inline CharacterSpec random_person(Seed b) {
    Random a(b, Stream::Scenario, 1);
    CharacterSpec s;
    s.sex = a.uniform() < 0.5 ? Sex::male : Sex::female;
    const bool male = s.sex == Sex::male;
    s.age_years = 18 + 57 * a.uniform();
    s.height_cm = std::clamp(a.normal(male ? 175 : 162, 7), 145.0, 208.0);
    s.fat_share = std::clamp(a.normal(male ? 0.22 : 0.32, 0.08), male ? 0.08 : 0.16, 0.50);
    const double m = s.height_cm / 100, ffmi_start = std::clamp(a.normal(male ? 19 : 15.5, 1.5), male ? 15.5 : 13.0, male ? 23.0 : 19.0);
    s.weight_kg = std::max(ffmi_start / (1 - s.fat_share), Params{}.bmi_start_min + 0.5) * m * m;
    s.activity = 0.6 + a.uniform();
    return s;
}

/// Random behaviour that changes every eight weeks: diets, overeating, training breaks, excessive volume, short sleep.
/// Unless forced, people who are thin or close to the lower fat limit do not restrict food.
inline DayInput random_day(const Character& c, std::uint64_t day, const Params& p, bool forced) {
    Random phase(c.seed, Stream::Scenario, 1000 + day / 56), h(c.seed, Stream::Scenario, 100000 + day);
    const double fat_min = c.sex == Sex::male ? p.fat_min_male : p.fat_min_female;
    double offset = -700 + 1400 * phase.uniform();
    const double m = c.height_cm / 100, bmi = body_weight_kg(c, p) / (m * m);
    if (!forced && (fat_share(c, p) < fat_min + 0.04 || bmi < 18.5)) offset = std::max(offset, 0.0);
    const double set = std::max(0.0, -10 + 45 * phase.uniform()), load = 0.4 + 0.55 * phase.uniform();
    const double cardio = std::max(0.0, -30 + 90 * phase.uniform()), sleep = 4.5 + 4.5 * phase.uniform(), carb = 0.1 + 0.8 * phase.uniform();
    DayInput d;
    if (day % 2 == 0 && set > 0) {   // one random number per line: C++ does not guarantee argument evaluation order
        const double failure_share = h.uniform(), duration = 30 + 60 * h.uniform();
        d.training = even_training(set / 3.5, load, failure_share, duration);
    }
    if (day % 3 == 0 && cardio > 0) d.cardio = {cardio, 0.4 + 0.55 * h.uniform()};
    // People who train eat a little more; when forced, exercise energy is not replaced.
    const double exercise = forced ? 0 : gross_exercise_kcal(c, p.met_lifting, d.training.duration_minutes, p) + gross_exercise_kcal(c, met_cardio(c, d.cardio.intensity, p), d.cardio.minutes, p);
    d.intake_kcal = std::clamp(intake_appetite_kcal(c, exercise, p) + offset + h.normal(0, 300), 0.0, 9000.0);
    d.protein_g = 0.18 * d.intake_kcal / 4;
    d.carb_g = carb * 0.8 * d.intake_kcal / 4;
    d.sleep_hours = std::clamp(sleep + h.normal(0, 1), 0.0, 12.0);
    return d;
}

/// 20 characters x 1,000 days, including reasons. Compared with the first line of core/tests/hash_reference.txt.
inline std::uint64_t fingerprint(const Params& p) {
    std::uint64_t h = 0;
    for (Seed b = 1; b <= 20; ++b) {
        Character c = create_character(random_person(b), p, b).value;
        for (int i = 0; i < 1000; ++i)
            for (const auto& a : advance_day(c, random_day(c, c.day, p, false), p).value.reason) { std::uint64_t k = 0; std::memcpy(&k, &a.delta, sizeof k); h = (h ^ k) * 0x100000001b3ULL; }
        h = (h ^ hash_state(c)) * 0x100000001b3ULL;
    }
    return h;
}
}  // namespace ref
