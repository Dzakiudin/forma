// Mechanisms hypertrophy and muscle_loss.
#include "forma/hypertrophy.hpp"
#include <algorithm>
#include "forma/mathematics.hpp"

namespace forma {

double equilibrium_size(double v, double ceiling, const Params& p) {
    return v > 0 ? 1 + (ceiling - 1) * (1 - det_exp(-v / p.volume_ref_sets)) : 1;
}
double protein_factor(double g_per_kg, const Params& p) {
    const double short_ = (p.protein_sufficient_g_per_kg - g_per_kg) / p.protein_range_g_per_kg;
    return clamp(1 - p.protein_loss * std::max(0.0, short_), p.protein_min_factor, 1);
}
double weekly_volume(const Character& c, int s) {
    double v = 0;
    for (const auto& h : c.muscle_sets) v += h[static_cast<std::size_t>(s)];
    return v;
}
double mean_weekly_volume(const Character& c) {
    double v = 0, weighting = 0;
    for (int s = 0; s < kSlotCount; ++s) {
        const double w = kMuscle[static_cast<std::size_t>(s / kSides)].share;
        v += w * weekly_volume(c, s);
        weighting += w;
    }
    return v / weighting;
}
double total_size(const Character& c, int s, const Params& p) {
    return c.size[static_cast<std::size_t>(s)] * std::max(0.0, 1 + p.muscle_share_of_lean * c.lean_energy_kg / c.start_muscle_kg);
}
double reserve_factor(double rir, const Params& p) {
    return clamp(1 - p.rir_loss_per_rep * std::max(0.0, rir - p.rir_full_stimulus), 0, 1);
}
double rest_factor(double seconds, const Params& p) {
    return mix(p.short_rest_factor, 1, ramp(seconds, p.rest_short_seconds, p.rest_sufficient_seconds));
}
double load_factor(double fraction, const Params& p) { return ramp(fraction, p.zero_load_fraction, p.full_load_fraction); }

double step_hypertrophy(Character& c, double nutrition_factor, double sleep_factor, const Params& p) {
    const double k = p.adaptation_rate_per_week / kDaysPerWeek;
    double total = 0;
    for (int s = 0; s < kSlotCount; ++s) {
        const auto i = static_cast<std::size_t>(s);
        double& m = c.size[i];
        const double difference = equilibrium_size(weekly_volume(c, s), c.talent.muscle_ceiling, p) - m;
        double rate = k;
        if (difference > 0) rate *= c.talent.muscle_response * nutrition_factor * sleep_factor * (m < c.peak[i] ? p.muscle_memory_multiplier : 1);
        const double dm = difference * rate;
        m += dm;
        c.peak[i] = std::max(c.peak[i], m);
        total += dm * kMuscle[i / kSides].share / kSides;
    }
    return total * c.start_muscle_kg;
}

}  // namespace forma
