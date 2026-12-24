// Mechanisms vo2max_up and vo2max_down.
#include "forma/cardio.hpp"
#include <algorithm>
#include "forma/mathematics.hpp"

namespace forma {

double cardio_dose(const Cardio& k, const Params& p) {   // equivalent minutes at the reference intensity
    const double x = std::max(0.0, (k.intensity - p.vo2_intensity_zero) / (p.vo2_intensity_ref - p.vo2_intensity_zero));
    return k.minutes * det_pow(x, p.vo2_intensity_exponent);
}
double vo2max_ml_per_kg(const Character& c, const Params& p) { return c.vo2max_l * kMlPerL / tissue_weight_kg(c, p); }
double met_cardio(const Character& c, double intensity, const Params& p) {
    return intensity * vo2max_ml_per_kg(c, p) / p.vo2_rest_ml_per_kg_minute;
}
double hr_max(const Character& c, const Params& p) { return p.hr_max_intercept - p.hr_max_per_year * age_years(c) + c.talent.hr_offset; }

void step_vo2max(Character& c, const Params& p) {
    double dose = 0;
    for (const double d : c.cardio_dose) dose += d;
    const double target = c.vo2_base_l * (1 + p.vo2_gain_ceiling * c.talent.vo2_response * (1 - det_exp(-dose / p.vo2_ref_dose)));
    if (target >= c.vo2max_l) {
        c.vo2max_l += (target - c.vo2max_l) * daily_share(p.vo2_gain_tau_days);
        c.vo2_ref_l = c.vo2max_l;       // starting point if training stops later
    } else {
        const double base = std::max(target, c.vo2_ref_l * (1 - p.vo2_detraining_share));
        c.vo2max_l -= std::max(0.0, c.vo2max_l - base) * daily_share(p.vo2_detraining_tau_days);
    }
}

}  // namespace forma
