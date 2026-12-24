// Mechanism: injury. M1 only computes the chance and the event; consequences come in M5.
#pragma once
#include "forma/session.hpp"

namespace forma {
double base_rate_per_1000_hours(double mean_load_fraction, const Params& p);
double risk_factor(const Character& c, const TrainingSummary& r, const Params& p);
double injury_chance(const Character& c, const TrainingSummary& r, const Params& p);
/// Index of the injured muscle slot, or -1.
int draw_injury(const Character& c, const TrainingSummary& r, const Params& p);
}  // namespace forma
