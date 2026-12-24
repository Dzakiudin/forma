// Mechanisms: glycogen_water, gut_content, fluid, scale_error.
#pragma once
#include "forma/character.hpp"

namespace forma {
double glycogen_target_kg(const Character& c, double carb_g_per_kg, const Params& p);
double delta_glycogen_kg(const Character& c, double carb_g_per_kg, double set_count, const Params& p);
double gut_target_kg(double intake_kcal, const Params& p);
}  // namespace forma
