// One day: check the input, compute on a copy, check the result, and only then store it.
#include "forma/day.hpp"
#include <algorithm>
#include <cmath>
#include "forma/injury.hpp"
#include "forma/hypertrophy.hpp"
#include "forma/strength.hpp"
#include "forma/mathematics.hpp"
#include "forma/recovery.hpp"
#include "forma/scale.hpp"

namespace forma {
namespace {

/// Name of the invalid field, or nullptr when everything is valid.
const char* invalid_input(const DayInput& in, const Params& p) {
    const auto outside = [](double x, double max) { return !(x >= 0 && x <= max); };   // NaN always counts as outside
    const auto any_outside = [&](const auto& a, double max) { return std::any_of(a.begin(), a.end(), [&](double x) { return outside(x, max); }); };
    if (outside(in.intake_kcal, p.intake_max_kcal)) return "intake_kcal";
    if (outside(in.protein_g * p.kcal_per_g_protein, in.intake_kcal + kTolerance)) return "protein_g";
    if (outside(in.carb_g * p.kcal_per_g_carb, in.intake_kcal - in.protein_g * p.kcal_per_g_protein + kTolerance)) return "carb_g";
    if (outside(in.sleep_hours, kHoursPerDay)) return "sleep_hours";
    if (outside(in.cardio.minutes, kMinutesPerDay)) return "cardio.minutes";
    if (outside(in.cardio.intensity, p.intensity_max)) return "cardio.intensity";
    const auto& l = in.training;
    const double max = p.max_sets_per_day;
    if (any_outside(l.effective_sets, max)) return "training.effective_sets";
    if (any_outside(l.total_sets, max)) return "training.total_sets";
    for (std::size_t i = 0; i < l.total_sets.size(); ++i)
        if (outside(l.failed_sets[i], l.total_sets[i] + kTolerance)) return "training.failed_sets";
    if (any_outside(l.lift_sets, max)) return "training.lift_sets";
    if (any_outside(l.max_load, 2)) return "training.max_load";
    if (outside(l.duration_minutes, kMinutesPerDay - in.cardio.minutes)) return "training.duration_minutes";
    if (outside(l.set_count, max * kLiftCount)) return "training.set_count";
    if (outside(l.load_sum, 2 * l.set_count + kTolerance)) return "training.load_sum";
    return nullptr;
}

struct Rincian {   // what is needed to build the reasons
    double delta_glycogen_kg = 0, protein_g_per_kg = 0, carb_g_per_kg = 0, sleep_loss = 0, nutrition_factor = 1, sleep_factor = 1;
    int injured_slot = -1;
    EnergyBalance energy{};
};

void compose_reason(const Character& a, const Character& c, const DayInput& in, const Rincian& r, const Params& p, std::vector<Reason>& outgoing) {
    const auto add = [&](Mechanism m, const char* object, double delta, const char* unit, FactorList f = {}) {
        if (delta != 0) outgoing.push_back({m, object, delta, unit, f});
    };
    const auto& e = r.energy;
    // What moves the scale. The sum equals the change in the reading exactly.
    add(Mechanism::energy_fat, "body", e.delta_fat_kg, "kg", {{{"energy_incoming_kcal", e.incoming}, {"energy_outgoing_kcal", e.outgoing()}}});
    add(Mechanism::energy_lean, "body", e.delta_lean_energy_kg + e.delta_lean_decay_kg, "kg",
           {{{"energy_incoming_kcal", e.incoming}, {"energy_outgoing_kcal", e.outgoing()}, {"partition_multiplier", e.phi}, {"protein_g_per_kg", r.protein_g_per_kg}}});
    for (std::size_t o = 0; o < kMuscle.size(); ++o) {
        double dm = 0, v = 0;
        for (int side = 0; side < kSides; ++side) {
            const int s = slot(static_cast<Muscle>(o), side);
            dm += (c.size[static_cast<std::size_t>(s)] - a.size[static_cast<std::size_t>(s)]) * kMuscle[o].share / kSides * a.start_muscle_kg;
            v += weekly_volume(c, s) / kSides;
        }
        add(dm > 0 ? Mechanism::hypertrophy : Mechanism::muscle_loss, kMuscle[o].id, dm, "kg",
               {{{"set_effective_weekly", v}, {"protein", r.nutrition_factor}, {"sleep", r.sleep_factor}}});
    }
    const double old_device = a.scale_kg - body_weight_kg(a, p), new_device = c.scale_kg - body_weight_kg(c, p);
    add(Mechanism::glycogen_water, "body", r.delta_glycogen_kg * (1 + p.water_per_glycogen), "kg", {{{"carb_g_per_kg", r.carb_g_per_kg}, {"set", in.training.set_count}}});
    add(Mechanism::gut_content, "body", c.gut_kg - a.gut_kg, "kg", {{{"energy_incoming_kcal", e.incoming}}});
    add(Mechanism::fluid, "body", c.fluid_kg - a.fluid_kg, "kg");
    add(Mechanism::scale_error, "scale", new_device - old_device, "kg");
    // What does not move the scale.
    for (std::size_t g = 0; g < kLift.size(); ++g) {
        const double dn = neural(c, static_cast<Lift>(g)) - neural(a, static_cast<Lift>(g));
        add(dn > 0 ? Mechanism::skill : Mechanism::skill_down, kLift[g].id, dn * kPercent, "percentage points of 1RM", {{{"last_load", c.last_load[g]}}});
    }
    const double dv = c.vo2max_l - a.vo2max_l;
    add(dv > 0 ? Mechanism::vo2max_up : Mechanism::vo2max_down, "body", dv, "L/minutes", {{{"cardio_minutes", in.cardio.minutes}, {"intensity", in.cardio.intensity}}});
    add(Mechanism::fatigue, "body", c.systemic_fatigue - a.systemic_fatigue, "0-1 scale", {{{"set", in.training.set_count}}});
    add(Mechanism::sleep_loss, "body", r.sleep_loss, "hours", {{{"synthesis_muscle", r.sleep_factor}, {"strength", sleep_strength_factor(c.sleep_debt_hours, p)}}});
    for (std::size_t o = 0; o < kMuscle.size(); ++o) {
        const auto s = static_cast<std::size_t>(slot(static_cast<Muscle>(o), 0));
        add(Mechanism::muscle_soreness, kMuscle[o].id, c.soreness[s] - a.soreness[s], "0-1 scale");
    }
    if (r.injured_slot >= 0)
        add(Mechanism::injury, kMuscle[static_cast<std::size_t>(r.injured_slot / kSides)].id, 1, "event", {{{"chance", injury_chance(a, in.training, p)}, {"risk_factor", risk_factor(a, in.training, p)}}});
}

Result<Rincian> run_day(Character& c, const DayInput& in, const Params& p) {
    if (const char* field = invalid_input(in, p)) return failed<Rincian>(Error::InvalidInput, field);
    Character n = c;
    Rincian r;
    const auto index = static_cast<std::size_t>(n.day % kDaysPerWeek);
    const double w = tissue_weight_kg(n, p);
    r.protein_g_per_kg = in.protein_g / w;
    r.carb_g_per_kg = in.carb_g / w;
    r.sleep_loss = sleep_loss_hours(n, in.sleep_hours);
    r.injured_slot = draw_injury(n, in.training, p);

    n.muscle_sets[index] = in.training.effective_sets;
    n.lift_sets[index] = in.training.lift_sets;
    n.cardio_dose[index] = cardio_dose(in.cardio, p);
    for (std::size_t g = 0; g < n.last_load.size(); ++g)
        if (in.training.lift_sets[g] > 0) n.last_load[g] = in.training.max_load[g];

    r.nutrition_factor = protein_factor(r.protein_g_per_kg, p);
    r.sleep_factor = sleep_synthesis_factor(r.sleep_loss, p);
    r.delta_glycogen_kg = delta_glycogen_kg(n, r.carb_g_per_kg, in.training.set_count, p);
    EnergyInput m;
    m.intake_kcal = in.intake_kcal;
    m.protein_g = in.protein_g;
    m.gross_exercise_kcal = gross_exercise_kcal(n, p.met_lifting, in.training.duration_minutes, p)
                          + gross_exercise_kcal(n, met_cardio(n, in.cardio.intensity, p), in.cardio.minutes, p);
    m.delta_glycogen_kg = r.delta_glycogen_kg;
    m.training_share = std::min(1.0, mean_weekly_volume(n) / p.phi_ref_sets);
    m.sleep_loss_hours = r.sleep_loss;
    m.delta_muscle_kg = step_hypertrophy(n, r.nutrition_factor, r.sleep_factor, p);
    r.energy = step_energy(n, m, p);
    n.lean_kg += m.delta_muscle_kg;
    n.glycogen_kg += r.delta_glycogen_kg;

    step_skill(n, p);
    step_vo2max(n, p);
    step_recovery(n, in.training, in.sleep_hours, p);

    n.gut_kg += (gut_target_kg(in.intake_kcal, p) - n.gut_kg) * p.gut_rate_per_day;
    n.fluid_kg = Random(n.seed, Stream::Fluid, n.day).normal(0, p.fluid_sd_kg);
    n.scale_kg = body_weight_kg(n, p) + Random(n.seed, Stream::Device, n.day).normal(0, p.device_sd_kg);
    ++n.day;
    const auto limit = check_limits(n, p);
    if (!limit.ok()) return failed<Rincian>(limit.error, limit.field);
    c = n;
    return {r, Error::None, ""};
}

}  // namespace

Error advance_day_fast(Character& c, const DayInput& in, const Params& p) { return run_day(c, in, p).error; }

Result<DayReport> advance_day(Character& c, const DayInput& in, const Params& p) {
    const Character start = c;
    const auto r = run_day(c, in, p);
    if (!r.ok()) return failed<DayReport>(r.error, r.field);
    Result<DayReport> h;
    h.value.day = c.day;
    h.value.energy = r.value.energy;
    h.value.scale_kg = c.scale_kg;
    h.value.delta_scale_kg = c.scale_kg - start.scale_kg;
    h.value.injured_slot = r.value.injured_slot;
    compose_reason(start, c, in, r.value, p, h.value.reason);
    return h;
}

DayInput ordinary_day(const Character& c, double offset_kcal, const Params& p) {
    DayInput d;
    d.intake_kcal = clamp(intake_appetite_kcal(c, 0, p) + offset_kcal, 0, p.intake_max_kcal);
    d.protein_g = std::min(p.default_protein_g_per_kg * tissue_weight_kg(c, p), d.intake_kcal * p.default_carb_share / p.kcal_per_g_protein);
    d.carb_g = d.intake_kcal * p.default_carb_share / p.kcal_per_g_carb;
    d.sleep_hours = c.talent.sleep_need_hours;
    return d;
}

}  // namespace forma
