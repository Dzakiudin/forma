// Injury mechanism: base rate from the literature, with small, bounded shifts.
#include "forma/injury.hpp"
#include "forma/mathematics.hpp"

namespace forma {

double base_rate_per_1000_hours(double load, const Params& p) {
    return mix(p.injury_light_per_1000_hours, p.injury_heavy_per_1000_hours, ramp(load, p.injury_light_load, p.injury_heavy_load));
}

double risk_factor(const Character& c, const TrainingSummary& r, const Params& p) {
    double fatigue = 0, familiarity = 0, weighting = 0;
    for (std::size_t i = 0; i < r.total_sets.size(); ++i) {
        fatigue += r.total_sets[i] * c.local_fatigue[i];
        familiarity += r.total_sets[i] * c.familiarity[i];
        weighting += r.total_sets[i];
    }
    if (weighting <= 0) return 1;
    return clamp(1 + p.injury_fatigue_weight * (fatigue / weighting - p.injury_ref_fatigue) + p.injury_spike_weight * (p.injury_ref_familiarity - familiarity / weighting),
                 p.injury_min_factor, p.injury_max_factor);
}

double injury_chance(const Character& c, const TrainingSummary& r, const Params& p) {
    const double hours = r.duration_minutes / kMinutesPerHour;
    return 1 - det_exp(-base_rate_per_1000_hours(r.mean_load(), p) * risk_factor(c, r, p) * hours / kThousand);
}

int draw_injury(const Character& c, const TrainingSummary& r, const Params& p) {
    double total = 0;
    for (const double x : r.total_sets) total += x;
    if (total <= 0 || r.duration_minutes <= 0) return -1;
    Random a(c.seed, Stream::Injury, c.day);
    if (a.uniform() >= injury_chance(c, r, p)) return -1;
    double x = a.uniform() * total;
    for (int s = 0; s < kSlotCount; ++s) {
        x -= r.total_sets[static_cast<std::size_t>(s)];
        if (x < 0) return s;
    }
    return kSlotCount - 1;
}

}  // namespace forma
