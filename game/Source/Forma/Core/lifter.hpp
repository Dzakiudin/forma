// The person in the prototype: average talent, two years of three sessions a week, simulated day by day.
// Plain C++ without Unreal, so the figure exporter and the game use the same person.
#pragma once
#include "forma/day.hpp"
#include "forma/session.hpp"
#include "forma/strength.hpp"

namespace forma {
inline constexpr int kLifterDays = 728;

inline Character trained_lifter(const Params& p) {
    CharacterSpec spec;
    spec.height_cm = 178; spec.weight_kg = 76; spec.fat_share = 0.16; spec.average_talent = true;
    Character c = create_character(spec, p, 1).value;
    for (int day = 0; day < kLifterDays; ++day) {
        DayInput in = ordinary_day(c, 0, p);
        const int weekday = day % 7;
        if (weekday == 0 || weekday == 2 || weekday == 4) in.training = even_training(4, 0.8, 0.2, 70);
        if (advance_day_fast(c, in, p) != Error::None) break;
    }
    // Two easy days, so the first set starts fresh.
    for (int day = 0; day < 2; ++day) advance_day_fast(c, ordinary_day(c, 0, p), p);
    return c;
}
}  // namespace forma
