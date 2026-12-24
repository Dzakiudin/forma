// Mechanisms skill and skill_down.
#include "forma/strength.hpp"
#include <algorithm>
#include "forma/hypertrophy.hpp"
#include "forma/mathematics.hpp"

namespace forma {

double neural(const Character& c, Lift g) {
    const auto i = static_cast<std::size_t>(g);
    return c.neural_fast[i] + c.neural_slow[i];
}

double role_mean(Lift g, const PerSlot<double>& value) {
    const auto& role = kLift[static_cast<std::size_t>(g)].role;
    double total = 0, weighting = 0;
    for (std::size_t s = 0; s < value.size(); ++s) {
        const double w = role[s / kSides];
        total += w * value[s];
        weighting += w;
    }
    return total / weighting;
}

double one_rm_kg(const Character& c, Lift g, const Params& p) {
    const auto& info = kLift[static_cast<std::size_t>(g)];
    PerSlot<double> size{};
    for (int s = 0; s < kSlotCount; ++s) size[static_cast<std::size_t>(s)] = total_size(c, s, p);
    double base = info.coefficient * c.start_muscle_kg * c.talent.strength;
    if (c.sex == Sex::female) base *= info.region == Region::upper ? p.strength_upper_female : p.strength_lower_female;
    return base * role_mean(g, size) * (1 + neural(c, g));
}

void step_skill(Character& c, const Params& p) {
    const auto toward = [](double& n, double target, double tau_up, double tau_down, double fast) {
        const bool up = target > n;
        n += (target - n) * daily_share((up ? tau_up : tau_down) * kDaysPerWeek) * (up ? fast : 1);
    };
    for (std::size_t g = 0; g < c.neural_fast.size(); ++g) {
        double s = 0;
        for (const auto& h : c.lift_sets) s += h[g];
        const double volume = std::min(1.0, s) * (1 + p.neural_volume_bonus * (1 - det_exp(-(std::max(1.0, s) - 1) / p.neural_volume_ref_sets)));
        const double load = mix(p.neural_light_load_factor, 1, ramp(c.last_load[g], p.neural_low_load, p.neural_full_load));
        toward(c.neural_fast[g], p.neural_fast_share * volume, p.neural_fast_tau_weeks, p.neural_fast_loss_tau_weeks, load);
        toward(c.neural_slow[g], p.neural_slow_share * volume, p.neural_slow_tau_weeks, p.neural_slow_loss_tau_weeks, load);
    }
}

}  // namespace forma
