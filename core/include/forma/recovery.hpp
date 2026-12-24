// Mechanisms: fatigue, sleep_loss, muscle_soreness.
#pragma once
#include "forma/character.hpp"
#include "forma/session.hpp"

namespace forma {
double sleep_loss_hours(const Character& c, double sleep_hours);
double sleep_synthesis_factor(double lost_hours, const Params& p);
double sleep_strength_factor(double lost_hours, const Params& p);
double sleep_endurance_factor(double lost_hours, const Params& p);
/// 1 = fresh. Combines local fatigue, systemic fatigue and sleep debt for one lift.
double readiness_factor(const Character& c, Lift g, const Params& p);
void step_recovery(Character& c, const TrainingSummary& r, double sleep_hours, const Params& p);
}  // namespace forma
