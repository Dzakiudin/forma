// Mechanisms: skill, skill_down. 1RM = base x muscle size x (1 + n).
#pragma once
#include "forma/character.hpp"

namespace forma {
double neural(const Character& c, Lift g);
double one_rm_kg(const Character& c, Lift g, const Params& p);    // fresh, without fatigue
/// Role-weighted average of a per-slot value.
double role_mean(Lift g, const PerSlot<double>& value);
void step_skill(Character& c, const Params& p);
}  // namespace forma
