// Mechanisms energy_fat and energy_lean.
#include "forma/energy.hpp"
#include <algorithm>
#include "forma/mathematics.hpp"

namespace forma {

double gross_exercise_kcal(const Character& c, double met, double minutes, const Params& p) {
    return std::max(0.0, met - 1) * p.kcal_per_met_kg_hour * tissue_weight_kg(c, p) * minutes / kMinutesPerHour;
}

double intake_appetite_kcal(const Character& c, double exercise_gross, const Params& p) {
    const double berubah = (c.fat_kg - c.start_fat_kg) + (c.lean_kg - c.start_lean_kg) - trained_muscle_kg(c);
    return std::max(0.0, c.start_maintenance_kcal + exercise_gross * (1 - p.exercise_compensation) - p.appetite_kcal_per_kg * berubah);
}

double partition_multiplier(const Character& c, const EnergyInput& m, double deficit_kcal, const Params& p) {
    if (deficit_kcal <= 0) return 1;   // in a surplus, lean follows the plain Forbes split
    const double w = tissue_weight_kg(c, p);
    const double week_ago = c.tissue_weight[c.day % kDaysPerWeek];
    const double rate = (week_ago - w) / w;
    const double protein = mix(p.phi_protein_min_factor, 1, ramp(m.protein_g / w, p.phi_protein_low_g_per_kg, p.protein_sufficient_g_per_kg));
    const double slow = mix(1, p.phi_rate_min_factor, ramp(rate, p.phi_safe_rate_per_week, p.phi_fast_rate_per_week));
    const double protected_ = 1 - (1 - p.phi_deficit_training) * clamp(m.training_share, 0, 1) * protein * slow;
    return protected_ * (1 + p.phi_sleep_per_hour * m.sleep_loss_hours);   // applies with or without training (SLP-03)
}

EnergyBalance step_energy(Character& c, const EnergyInput& m, const Params& p) {
    EnergyBalance n;
    const double w = tissue_weight_kg(c, p);
    n.incoming = m.intake_kcal;
    n.rest = c.start_ree_kcal + p.gamma_fat_kcal_per_kg * (c.fat_kg - c.start_fat_kg)
                                  + p.gamma_lean_kcal_per_kg * (c.lean_kg - c.start_lean_kg);
    n.activity = p.activity_kcal_per_kg * c.activity * (w + c.gut_kg);
    n.exercise = m.gross_exercise_kcal * (1 - p.exercise_compensation);
    const double share_protein = m.intake_kcal > 0 ? m.protein_g * p.kcal_per_g_protein / m.intake_kcal : 0;
    n.tef = m.intake_kcal * std::max(0.0, p.tef_base + p.tef_per_protein_share * (share_protein - p.tef_ref_protein));
    // Adaptation follows the gap between intake and starting maintenance, after exercise energy is removed.
    const double target = c.talent.adaptation * (m.intake_kcal - n.exercise - c.start_maintenance_kcal);
    c.adaptation_kcal += (target - c.adaptation_kcal) * daily_share(p.adaptation_tau_days);
    n.adaptation = c.adaptation_kcal;

    // The remaining energy is split between fat and lean. Muscle growth from training is paid first.
    const double rho_f = p.rho_fat_mj_per_kg + p.storage_cost_fat_kcal_per_kg * kMjPerKcal;
    const double rho_l = p.rho_lean_mj_per_kg + p.storage_cost_lean_kcal_per_kg * kMjPerKcal;
    n.delta_lean_decay_kg = -c.lean_protected_kg * daily_share(p.protected_lean_tau_days);
    const double remaining_mj = (n.incoming - n.rest - n.activity - n.exercise - n.tef - n.adaptation) * kMjPerKcal
                         - p.rho_glycogen_mj_per_kg * m.delta_glycogen_kg - rho_l * (m.delta_muscle_kg + n.delta_lean_decay_kg);
    n.phi = partition_multiplier(c, m, -remaining_mj, p);
    c.tissue_weight[c.day % kDaysPerWeek] = w;
    const double forbes = p.forbes_kg / c.fat_kg;
    n.delta_fat_kg = remaining_mj / (rho_f + forbes * n.phi * rho_l);
    n.delta_lean_energy_kg = forbes * n.phi * n.delta_fat_kg;
    n.storage_cost = p.storage_cost_fat_kcal_per_kg * n.delta_fat_kg
                   + p.storage_cost_lean_kcal_per_kg * (n.delta_lean_energy_kg + n.delta_lean_decay_kg + m.delta_muscle_kg);

    const double lean = n.delta_lean_energy_kg + n.delta_lean_decay_kg;
    c.fat_kg += n.delta_fat_kg;
    c.lean_kg += lean;
    c.lean_energy_kg += lean;
    c.lean_protected_kg += n.delta_lean_decay_kg + (n.phi - 1) * forbes * n.delta_fat_kg;
    return n;
}

}  // namespace forma
