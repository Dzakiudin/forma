// Mechanisms: vo2max_up, vo2max_down.
#pragma once
#include "forma/character.hpp"

namespace forma {
struct Cardio { double minutes = 0, intensity = 0; };   // intensity = share of VO2max
double cardio_dose(const Cardio& k, const Params& p);
double met_cardio(const Character& c, double intensity, const Params& p);
double vo2max_ml_per_kg(const Character& c, const Params& p);
double hr_max(const Character& c, const Params& p);
void step_vo2max(Character& c, const Params& p);
}  // namespace forma
