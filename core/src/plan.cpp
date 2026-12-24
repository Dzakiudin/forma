// From weekly plan to daily input, including the safety rules for deficits.
#include "forma/plan.hpp"
#include <algorithm>
#include "forma/mathematics.hpp"

namespace forma {

const Phase& phase_at(const Plan& r, std::uint64_t day) {
    std::size_t i = 0;
    while (i + 1 < r.size() && r[i + 1].start_day <= static_cast<double>(day)) ++i;
    return r[i];
}

PlanDay compose_day(const Character& c, const Plan& r, const Params& p) {
    const Phase& f = phase_at(r, c.day);
    PlanDay h;
    DayInput& d = h.input;
    const auto nth_day = c.day % kDaysPerWeek;
    if (nth_day < 2 * kSessionsPerWeek) {
        const double set = f.weekly_sets / kSessionsPerWeek;
        if (nth_day % 2 == 0 && set > 0) d.training = even_training(set, f.load, 0, set * kLiftCount * p.minutes_per_set);
        if (nth_day % 2 == 1 && f.cardio_minutes > 0) d.cardio = {f.cardio_minutes / kSessionsPerWeek, f.cardio_intensity};
    }
    const double exercise = gross_exercise_kcal(c, p.met_lifting, d.training.duration_minutes, p)
                          + gross_exercise_kcal(c, met_cardio(c, d.cardio.intensity, p), d.cardio.minutes, p);
    double offset = f.offset_kcal;
    if (offset < 0) {
        const double m = c.height_cm / kCmPerM;
        const double fat_min = c.sex == Sex::male ? p.fat_min_male : p.fat_min_female;
        h.deficit_held = tissue_weight_kg(c, p) / (m * m) < p.deficit_bmi_min || fat_share(c, p) < fat_min + p.deficit_fat_margin;
        if (h.deficit_held) offset = 0;
    }
    d.intake_kcal = offset == 0 ? intake_appetite_kcal(c, exercise, p) : c.start_maintenance_kcal + exercise * (1 - p.exercise_compensation) + offset;
    d.intake_kcal = clamp(d.intake_kcal, 0, p.intake_max_kcal);
    d.protein_g = std::min(f.protein_g_per_kg * tissue_weight_kg(c, p), p.protein_share_max * d.intake_kcal / p.kcal_per_g_protein);
    const double remaining = d.intake_kcal - d.protein_g * p.kcal_per_g_protein;
    d.carb_g = std::min(clamp(f.carb_share, 0, 1) * d.intake_kcal, remaining) / p.kcal_per_g_carb;
    d.sleep_hours = f.sleep_hours > 0 ? f.sleep_hours : c.talent.sleep_need_hours;
    return h;
}

}  // namespace forma
