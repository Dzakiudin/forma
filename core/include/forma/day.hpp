// One simulated day, with a reason for every change.
#pragma once
#include <array>
#include <vector>
#include "forma/energy.hpp"
#include "forma/cardio.hpp"
#include "forma/session.hpp"

namespace forma {

struct DayInput {
    double intake_kcal = 0, protein_g = 0, carb_g = 0;
    double sleep_hours = 0;
    TrainingSummary training{};
    Cardio cardio{};
};

struct Factor { const char* name = ""; double value = 0; };

using FactorList = std::array<Factor, 4>;

struct Reason {
    Mechanism mechanism = Mechanism::energy_fat;
    const char* object = "";           // muscle or lift id, or "body"
    double delta = 0;
    const char* unit = "";          // "kg" for everything that moves the scale
    FactorList factor{};
};

struct DayReport {
    std::uint64_t day = 0;
    EnergyBalance energy{};
    double scale_kg = 0, delta_scale_kg = 0;
    int injured_slot = -1;
    std::vector<Reason> reason;
};

Result<DayReport> advance_day(Character& c, const DayInput& in, const Params& p);
/// Same, without building the reasons. For mass tests.
Error advance_day_fast(Character& c, const DayInput& in, const Params& p);
/// Balanced eating by appetite: 1.6 g/kg protein and half the energy from carbohydrate, plus an offset.
DayInput ordinary_day(const Character& c, double offset_kcal, const Params& p);

}  // namespace forma
