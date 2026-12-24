// Mechanisms glycogen_water and gut_content. Fluid and scale error are drawn in day.cpp.
#include "forma/scale.hpp"
#include <algorithm>
#include "forma/mathematics.hpp"

namespace forma {

double glycogen_target_kg(const Character& c, double carb, const Params& p) {
    const double factor = carb < p.carb_normal_g_per_kg
        ? mix(p.glycogen_factor_low, 1, ramp(carb, p.carb_low_g_per_kg, p.carb_normal_g_per_kg))
        : mix(1, p.glycogen_factor_high, ramp(carb, p.carb_normal_g_per_kg, p.carb_high_g_per_kg));
    return (c.start_muscle_kg + trained_muscle_kg(c)) * p.glycogen_normal_g_per_kg_muscle / kGramPerKg * factor;
}

double delta_glycogen_kg(const Character& c, double carb, double set_count, const Params& p) {
    const double content = (glycogen_target_kg(c, carb, p) - c.glycogen_kg) * p.glycogen_rate_per_day;
    return std::max(content - set_count * p.glycogen_per_set_g / kGramPerKg, -c.glycogen_kg * p.glycogen_max_use);
}

double gut_target_kg(double intake_kcal, const Params& p) { return p.gut_kg_per_1000_kcal * intake_kcal / kThousand; }

}  // namespace forma
