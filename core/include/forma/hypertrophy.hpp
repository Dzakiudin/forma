// Mechanisms: hypertrophy, muscle_loss. Muscle size moves toward an equilibrium set by volume.
#pragma once
#include "forma/character.hpp"

namespace forma {
double equilibrium_size(double sets_per_week, double ceiling, const Params& p);
double protein_factor(double protein_g_per_kg, const Params& p);
double weekly_volume(const Character& c, int slot);                 // effective sets in the last 7 days
double mean_weekly_volume(const Character& c);                      // weighted by muscle share
double total_size(const Character& c, int slot, const Params& p);   // includes muscle from the energy balance
/// Quality factors of one set, each 0..1.
double reserve_factor(double reserve_repetitions, const Params& p);
double rest_factor(double rest_seconds, const Params& p);
double load_factor(double fraction_1rm, const Params& p);
/// Updates the size of every muscle by one day; returns the total change in muscle mass (kg).
double step_hypertrophy(Character& c, double nutrition_factor, double sleep_factor, const Params& p);
}  // namespace forma
