// Set by set: current capacity, repetitions and stimulus.
#include "forma/session.hpp"
#include <algorithm>
#include <cmath>
#include "forma/hypertrophy.hpp"
#include "forma/strength.hpp"
#include "forma/mathematics.hpp"
#include "forma/recovery.hpp"
#include "forma/repetitions.hpp"

namespace forma {
namespace {
const LiftInfo& info(Lift g) { return kLift[static_cast<std::size_t>(g)]; }
double body_kg(const SessionState& s, Lift g, const Params& p) { return info(g).body_share * body_weight_kg(s.character, p); }
}  // namespace

SessionState begin_session(const Character& c) {
    SessionState s;
    s.character = c;
    return s;
}

double capacity_now_kg(const SessionState& s, Lift g, const Params& p) {
    return one_rm_kg(s.character, g, p) * readiness_factor(s.character, g, p) * (1 - role_mean(g, s.acute_fatigue));
}

double load_for(const SessionState& s, Lift g, int repetitions, double reserve, const Params& p) {
    const double f = fraction_for_repetitions(info(g).curve, repetitions + reserve, s.character.talent.repetitions_z, p);
    return std::max(0.0, f * capacity_now_kg(s, g, p) - body_kg(s, g, p));
}

Result<SetResult> resolve_set(SessionState& s, const SetPlan& plan, double quality, const Params& p) {
    const auto wrong = [](const char* b) { return failed<SetResult>(Error::InvalidInput, b); };
    if (static_cast<int>(plan.lift) < 0 || static_cast<int>(plan.lift) >= kLiftCount) return wrong("lift");
    if (!(plan.load_kg >= 0) || !std::isfinite(plan.load_kg)) return wrong("load_kg");
    if (plan.target_repetitions < 0) return wrong("target_repetitions");
    if (!(plan.rest_seconds >= 0) || !std::isfinite(plan.rest_seconds)) return wrong("rest_seconds");
    if (!(quality >= 0 && quality <= 1)) return wrong("quality");

    if (s.any_set) {
        const double remaining = det_exp(-plan.rest_seconds / p.acute_fatigue_tau_seconds);
        for (double& x : s.acute_fatigue) x *= remaining;
    }
    const auto& g = info(plan.lift);
    const double total = plan.load_kg + body_kg(s, plan.lift, p);
    SetResult h;
    h.fraction_1rm = total / capacity_now_kg(s, plan.lift, p);
    if (plan.target_repetitions == 0) return {h, Error::None, ""};
    if (h.fraction_1rm > 1 + kTolerance) {        // not lifted
        h.muscular_failure = true;
        return {h, Error::None, ""};
    }
    const double max = std::max(1.0, repetition_max(g.curve, h.fraction_1rm, s.character.talent.repetitions_z, p)
                                          * (1 - p.quality_repetition_loss * (1 - quality)));
    const int can = static_cast<int>(std::floor(max + kTolerance));
    h.repetitions = std::min(plan.target_repetitions, can);
    h.muscular_failure = plan.target_repetitions > can;
    h.reserve = h.muscular_failure ? 0 : max - h.repetitions;
    const double fb = load_factor(h.fraction_1rm, p);
    h.effective_sets = fb * reserve_factor(h.reserve, p) * (s.any_set ? rest_factor(plan.rest_seconds, p) : 1);

    auto& r = s.summary;
    const double usaha = p.acute_fatigue_per_set * h.repetitions / max;
    for (std::size_t i = 0; i < s.acute_fatigue.size(); ++i) {
        const int code = g.role[i / kSides];
        if (code == 0) continue;
        const double role = code == 2 ? 1 : p.assisting_set_weight;
        r.effective_sets[i] += role * h.effective_sets;
        r.total_sets[i] += role * fb;
        if (h.muscular_failure) r.failed_sets[i] += role * fb;
        s.acute_fatigue[i] = std::min(p.local_fatigue_max, s.acute_fatigue[i] + role * usaha);
    }
    const auto ig = static_cast<std::size_t>(plan.lift);
    const double fresh_fraction = total / one_rm_kg(s.character, plan.lift, p);
    r.lift_sets[ig] += fb;
    r.max_load[ig] = std::max(r.max_load[ig], fresh_fraction);
    r.set_count += 1;
    r.load_sum += fresh_fraction;
    s.any_set = true;
    return {h, Error::None, ""};
}

TrainingSummary end_session(const SessionState& s, double duration_minutes) {
    TrainingSummary r = s.summary;
    r.duration_minutes = duration_minutes;
    return r;
}

TrainingSummary even_training(double set, double fraction, double failure_share, double duration_minutes) {
    TrainingSummary r;
    r.effective_sets.fill(set);
    r.total_sets.fill(set);
    r.failed_sets.fill(set * failure_share);
    r.lift_sets.fill(set);
    r.max_load.fill(fraction);
    r.duration_minutes = duration_minutes;
    r.set_count = set * kLiftCount;
    r.load_sum = r.set_count * fraction;
    return r;
}
}  // namespace forma
