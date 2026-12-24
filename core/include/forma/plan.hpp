// A weekly plan that players can edit, turned into daily input. Used by FORMA Lab.
#pragma once
#include <vector>
#include "forma/day.hpp"

namespace forma {

struct Phase {                       // valid from start_day until the next phase
    double start_day = 0;
    double weekly_sets = 10;       // effective sets per muscle
    double load = 0.75;            // fraction of 1RM
    double offset_kcal = 0;          // 0 = eat by appetite; otherwise relative to starting needs
    double carb_share = 0.5;       // share of energy
    double protein_g_per_kg = 1.6;
    double sleep_hours = 0;           // 0 = whatever the character needs
    double cardio_minutes = 0;        // per week
    double cardio_intensity = 0.7; // share of VO2max
};
inline constexpr int kNumbersPerPhase = 9;
using Plan = std::vector<Phase>;

struct PlanDay {
    DayInput input{};
    bool deficit_held = false;   // a safety rule prevented a deficit today
};

const Phase& phase_at(const Plan& r, std::uint64_t day);
PlanDay compose_day(const Character& c, const Plan& r, const Params& p);
/// Lifting on days 0, 2, 4 and cardio on days 1, 3, 5 of every week.
inline constexpr int kSessionsPerWeek = 3;

}  // namespace forma
