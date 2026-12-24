// Mechanisms: energy_fat, energy_lean. Daily energy balance (END-01, END-04, END-15).
#pragma once
#include "forma/character.hpp"

namespace forma {

struct EnergyInput {
    double intake_kcal = 0, protein_g = 0;
    double gross_exercise_kcal = 0;   // before compensation
    double delta_muscle_kg = 0;         // growth or loss from today's training
    double delta_glycogen_kg = 0;
    double training_share = 0;         // 0 without lifting, 1 is enough to protect lean mass
    double sleep_loss_hours = 0;
};

struct EnergyBalance {                 // kcal per day, except masses
    double incoming = 0, rest = 0, activity = 0, exercise = 0, tef = 0, adaptation = 0, storage_cost = 0;
    double phi = 1;
    double delta_fat_kg = 0, delta_lean_energy_kg = 0, delta_lean_decay_kg = 0;
    [[nodiscard]] double outgoing() const { return rest + activity + exercise + tef + adaptation + storage_cost; }
};

/// Computes one day and updates fat, lean and adaptation. The caller changes muscle and glycogen.
EnergyBalance step_energy(Character& c, const EnergyInput& m, const Params& p);
/// phi: 1 = plain Forbes split, smaller = lean better protected, larger = more lean lost (short sleep).
double partition_multiplier(const Character& c, const EnergyInput& m, double deficit_kcal, const Params& p);
/// Intake by appetite: starting maintenance + net exercise - 95 kcal per kg gained (END-15).
double intake_appetite_kcal(const Character& c, double gross_exercise_kcal, const Params& p);
double gross_exercise_kcal(const Character& c, double met, double minutes, const Params& p);

}  // namespace forma
