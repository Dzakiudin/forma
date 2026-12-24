// One lifting session: set by set, with fatigue that recovers during rest.
#pragma once
#include "forma/character.hpp"

namespace forma {

struct SetPlan {
    Lift lift = Lift::squat;
    double load_kg = 0;            // external load; for pull-ups this is weight added at the waist
    int target_repetitions = 0;
    double rest_seconds = 0;     // before this set; ignored for the first set
};

struct SetResult {
    int repetitions = 0;
    double reserve = 0;            // repetitions still possible
    bool muscular_failure = false;
    double fraction_1rm = 0;          // relative to capacity at that moment
    double effective_sets = 0;         // for the prime movers
};

/// Session summary passed to the daily simulation. Can also be filled in directly for experiments.
struct TrainingSummary {
    PerSlot<double> effective_sets{}, total_sets{}, failed_sets{};
    PerLift<double> lift_sets{}, max_load{};
    double duration_minutes = 0, set_count = 0, load_sum = 0;   // load_sum / set_count = average load
    [[nodiscard]] double mean_load() const { return set_count > 0 ? load_sum / set_count : 0; }
};

struct SessionState {
    Character character{};           // a copy; a session never changes the original character
    PerSlot<double> acute_fatigue{};
    TrainingSummary summary{};
    bool any_set = false;
};

SessionState begin_session(const Character& c);
/// quality 0..1: neatness of technique. Only changes the repetition count and never adds growth.
Result<SetResult> resolve_set(SessionState& s, const SetPlan& plan, double quality, const Params& p);
double capacity_now_kg(const SessionState& s, Lift g, const Params& p);   // 1RM right now, including body weight
/// External load that leaves `reserve` repetitions after `repetitions`, given current capacity.
double load_for(const SessionState& s, Lift g, int repetitions, double reserve, const Params& p);
TrainingSummary end_session(const SessionState& s, double duration_minutes);
/// The same effective sets for every muscle and lift; used by experiments, not by the game.
TrainingSummary even_training(double effective_sets, double fraction_1rm, double failure_share, double duration_minutes);

}  // namespace forma
