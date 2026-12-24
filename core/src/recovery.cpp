// Mechanisms fatigue, sleep_loss and muscle_soreness. No mechanism ever reads soreness.
#include "forma/recovery.hpp"
#include <algorithm>
#include "forma/strength.hpp"
#include "forma/mathematics.hpp"

namespace forma {

double sleep_loss_hours(const Character& c, double sleep_hours) { return std::max(0.0, c.talent.sleep_need_hours - sleep_hours); }

double sleep_synthesis_factor(double short_, const Params& p) { return 1 - p.sleep_loss_synthesis * clamp(short_ / p.full_night_sleep_hours, 0, 1); }
// Performance loss does not grow under total sleep deprivation (SLP-02), so it stops at the reference value.
double sleep_strength_factor(double short_, const Params& p) { return 1 - p.sleep_loss_strength * clamp(short_ / p.short_sleep_ref_hours, 0, 1); }
double sleep_endurance_factor(double short_, const Params& p) { return 1 - p.sleep_loss_endurance * clamp(short_ / p.short_sleep_ref_hours, 0, 1); }

double readiness_factor(const Character& c, Lift g, const Params& p) {
    return (1 - role_mean(g, c.local_fatigue)) * (1 - p.systemic_fatigue_effect * c.systemic_fatigue) * sleep_strength_factor(c.sleep_debt_hours, p);
}

void step_recovery(Character& c, const TrainingSummary& r, double sleep_hours, const Params& p) {
    const double remaining_local = det_pow(0.5, 1 / p.local_fatigue_half_life_days);
    const double move = daily_share(p.doms_onset_tau_days), fade = daily_share(p.doms_fade_tau_days), forget = daily_share(p.doms_familiarity_tau_days);
    for (std::size_t i = 0; i < c.local_fatigue.size(); ++i) {
        const double usual = r.total_sets[i] - r.failed_sets[i];
        const double add = p.local_fatigue_per_set * (usual + p.local_fatigue_failure_multiplier * r.failed_sets[i]);
        c.local_fatigue[i] = std::min(p.local_fatigue_max, c.local_fatigue[i] + add) * remaining_local;

        c.pending_soreness[i] = std::min(1.0, c.pending_soreness[i] + p.doms_per_unfamiliar_set * r.total_sets[i] * (1 - c.familiarity[i]));
        const double onset = c.pending_soreness[i] * move;
        c.pending_soreness[i] -= onset;
        c.soreness[i] = std::min(1.0, c.soreness[i] * (1 - fade) + onset);
        c.familiarity[i] -= c.familiarity[i] * forget;
        if (r.total_sets[i] > 0) c.familiarity[i] += (1 - c.familiarity[i]) * p.doms_familiarity_per_session;
    }
    const double short_ = sleep_loss_hours(c, sleep_hours);
    const double load = p.systemic_fatigue_per_set * r.set_count + p.systemic_fatigue_per_lost_sleep_hour * short_;
    c.systemic_fatigue = std::min(1.0, c.systemic_fatigue * (1 - daily_share(p.systemic_fatigue_tau_days)) + load);
    c.sleep_debt_hours = c.sleep_debt_hours * (1 - daily_share(p.sleep_debt_tau_days)) + short_;
}

}  // namespace forma
