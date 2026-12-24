// Character creation, simple values derived from the state, and the model's range limits.
#include "forma/character.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include "forma/mathematics.hpp"

namespace forma {
namespace {

struct Drawer {   // talents are drawn in a fixed order; the tails are cut
    Random random;
    double z_max;
    bool mean;
    double z() { const double x = clamp(random.normal(0, 1), -z_max, z_max); return mean ? 0 : x; }
    double normal(double mu, double sd) { return mu + sd * z(); }
    double lognormal(double cv) {   // mean 1
        if (mean) return 1;
        const double var = det_log(1 + cv * cv);
        return det_exp(det_sqrt(var) * z() - var / 2);
    }
};

}  // namespace

Result<Character> create_character(const CharacterSpec& s, const Params& p, Seed seed) {
    using H = Result<Character>;
    const auto wrong = [](const char* field) -> H { return failed<Character>(Error::InvalidInput, field); };
    if (!std::isfinite(s.age_years)) return wrong("age_years");
    if (s.age_years < p.age_min_years) return failed<Character>(Error::AgeBelowLimit, "age_years");
    if (s.age_years > p.age_max_years) return wrong("age_years");
    if (!(s.height_cm >= p.height_min_cm && s.height_cm <= p.height_max_cm)) return wrong("height_cm");
    if (!(s.weight_kg > 0) || !std::isfinite(s.weight_kg)) return wrong("weight_kg");
    if (!(s.fat_share > 0 && s.fat_share < 1)) return wrong("fat_share");
    if (!(s.activity > 0) || !std::isfinite(s.activity)) return wrong("activity");
    if (s.sex != Sex::male && s.sex != Sex::female) return wrong("sex");
    const bool male = s.sex == Sex::male;

    Character c;
    c.seed = seed;
    c.sex = s.sex;
    c.start_age_years = s.age_years;
    c.height_cm = s.height_cm;
    c.activity = s.activity;

    const double ffm = s.weight_kg * (1 - s.fat_share);
    c.start_ree_kcal = p.ree_intercept_kcal + p.ree_per_lean_kg_kcal * ffm;
    c.start_maintenance_kcal = (c.start_ree_kcal + p.activity_kcal_per_kg * s.activity * s.weight_kg) / (1 - p.tef_base);
    c.start_muscle_kg = ffm * (male ? p.muscle_lean_ratio_male : p.muscle_lean_ratio_female);
    c.glycogen_kg = c.start_muscle_kg * p.glycogen_normal_g_per_kg_muscle / kGramPerKg;
    c.gut_kg = p.gut_kg_per_1000_kcal * c.start_maintenance_kcal / kThousand;
    c.fat_kg = c.start_fat_kg = s.weight_kg * s.fat_share;
    c.lean_kg = c.start_lean_kg = ffm - c.gut_kg - c.glycogen_kg * (1 + p.water_per_glycogen);
    c.start_weight_kg = c.scale_kg = s.weight_kg;

    Drawer u{Random(seed, Stream::Talent), p.talent_z_max, s.average_talent};
    c.talent.muscle_response = clamp(u.lognormal(p.response_cv), p.response_min, p.response_max);
    c.talent.muscle_ceiling = clamp(u.normal(p.ceiling_mean, p.ceiling_sd), p.ceiling_min, p.ceiling_max);
    c.talent.strength = u.lognormal(p.strength_base_cv);
    c.talent.repetitions_z = u.z();
    c.talent.adaptation = clamp(u.normal(p.adaptation_share, p.adaptation_sd), 0, p.adaptation_max_share);
    c.talent.sleep_need_hours = u.normal(p.sleep_need_hours, p.sleep_need_sd_hours);
    c.talent.vo2_response = u.lognormal(p.vo2_response_cv);
    c.talent.hr_offset = u.normal(0, p.hr_max_sd);
    const double vo2_per_ffm = u.normal(male ? p.vo2_base_male_ml : p.vo2_base_female_ml, p.vo2_base_sd_ml)
                             / (1 - (male ? p.vo2_fat_ref_male : p.vo2_fat_ref_female));
    c.vo2max_l = c.vo2_base_l = c.vo2_ref_l = vo2_per_ffm * ffm / kMlPerL;

    const double bmi = s.weight_kg / ((s.height_cm / kCmPerM) * (s.height_cm / kCmPerM));
    if (bmi < p.bmi_start_min) return wrong("bmi");
    if (s.fat_share < (male ? p.fat_min_male : p.fat_min_female) + p.start_fat_margin) return wrong("fat_share");
    c.size.fill(1);
    c.peak.fill(1);
    c.tissue_weight.fill(tissue_weight_kg(c, p));
    const auto limit = check_limits(c, p);
    if (!limit.ok()) return failed<Character>(Error::InvalidInput, limit.field);
    return {c, Error::None, ""};
}

double tissue_weight_kg(const Character& c, const Params& p) {
    return c.fat_kg + c.lean_kg + c.glycogen_kg * (1 + p.water_per_glycogen);
}
double body_weight_kg(const Character& c, const Params& p) { return tissue_weight_kg(c, p) + c.gut_kg + c.fluid_kg; }

double trained_muscle_kg(const Character& c) {
    double x = 0;
    for (std::size_t i = 0; i < c.size.size(); ++i) x += (c.size[i] - 1) * kMuscle[i / kSides].share / kSides;
    return x * c.start_muscle_kg;
}
double muscle_percent(const Character& c) { return kPercent * trained_muscle_kg(c) / c.start_muscle_kg; }
double measured_muscle_percent(const Character& c, const Params& p) { return muscle_percent(c) + Random(c.seed, Stream::Measure).normal(0, p.muscle_measurement_error_sd); }
double fat_share(const Character& c, const Params& p) { return c.fat_kg / body_weight_kg(c, p); }
double ffmi(const Character& c, const Params& p) {
    const double m = c.height_cm / kCmPerM;
    return (body_weight_kg(c, p) - c.fat_kg) / (m * m);
}
double age_years(const Character& c) { return c.start_age_years + static_cast<double>(c.day) / kDaysPerYear; }

Result<int> check_limits(const Character& c, const Params& p) {
    const auto outside = [](const char* b) { return failed<int>(Error::OutsideModelRange, b); };
    const double w = body_weight_kg(c, p), m = c.height_cm / kCmPerM, bmi = w / (m * m), f = c.fat_kg / w;
    if (!std::isfinite(w) || !std::isfinite(c.vo2max_l) || !std::isfinite(c.adaptation_kcal)) return outside("number");
    if (c.fat_kg <= 0 || c.lean_kg <= 0 || c.glycogen_kg < 0) return outside("mass");
    if (bmi < p.bmi_min || bmi > p.bmi_max) return outside("bmi");
    if (f < (c.sex == Sex::male ? p.fat_min_male : p.fat_min_female) || f > p.fat_max) return outside("fat_share");
    return {1, Error::None, ""};
}

std::uint64_t hash_state(const Character& c) {   // FNV-1a per 64-bit word
    constexpr std::uint64_t kStart = 0xcbf29ce484222325ULL, kTimes = 0x100000001b3ULL;
    std::array<std::uint64_t, sizeof(Character) / sizeof(std::uint64_t)> word{};
    std::memcpy(word.data(), &c, sizeof(Character));
    std::uint64_t h = kStart;
    for (const auto k : word) h = (h ^ k) * kTimes;
    return h;
}

}  // namespace forma
