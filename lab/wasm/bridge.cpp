#include "bridge.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#include "../../cli/reference.hpp"
#include "forma/injury.hpp"
#include "forma/strength.hpp"
#include "forma/plan.hpp"

using namespace forma;
namespace {
const Params P{};
std::string message;
constexpr int kReason = kMechanismCount + kMuscleCount + 4 * kLiftCount;

CharacterSpec read_spec(const double* s, bool mean) {
    CharacterSpec c;
    c.sex = s[0] < 0.5 ? Sex::male : Sex::female;
    c.age_years = s[1]; c.height_cm = s[2]; c.weight_kg = s[3]; c.fat_share = s[4]; c.activity = s[5];
    c.average_talent = mean;
    return c;
}
Plan read_plan(const double* f, int n) {
    Plan r(static_cast<std::size_t>(std::max(1, n)));
    for (std::size_t i = 0; i < r.size() && n > 0; ++i, f += kNumbersPerPhase) r[i] = {f[0], f[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8]};
    return r;
}

struct Recorder {   // running totals that are not part of the character state
    double selamat = 1, hours = 0, held = 0, intake = 0;
    std::array<double, kDaysPerWeek> fatigue{};
    void before(const Character& c, const PlanDay& h) {
        selamat *= 1 - injury_chance(c, h.input.training, P);
        hours += (h.input.training.duration_minutes + h.input.cardio.minutes) / 60;
        held += h.deficit_held;
        intake = h.input.intake_kcal;
    }
    void after(const Character& c) { fatigue[c.day % kDaysPerWeek] = c.systemic_fatigue; }
    void write(const Character& c, double* k) const {
        k[mWeight] = tissue_weight_kg(c, P); k[mScale] = c.scale_kg; k[mFat] = c.fat_kg; k[mLean] = c.lean_kg;
        k[mMuscleKg] = trained_muscle_kg(c); k[mMusclePercent] = muscle_percent(c); k[mMeasuredMuscle] = measured_muscle_percent(c, P);
        k[mStrength] = one_rm_kg(c, Lift::squat, P) + one_rm_kg(c, Lift::bench_press, P) + one_rm_kg(c, Lift::deadlift, P);
        k[mSquat] = one_rm_kg(c, Lift::squat, P);
        k[mVo2] = vo2max_ml_per_kg(c, P);
        double l = 0; for (double x : fatigue) l += x;
        k[mFatigue] = l / static_cast<double>(fatigue.size());
        k[mInjury] = 1 - selamat; k[mHours] = hours; k[mHeld] = held; k[mIntake] = intake;
        k[mGlycogenWater] = c.glycogen_kg * (1 + P.water_per_glycogen);
        k[mGutFluid] = c.scale_kg - k[mWeight];
    }
};

/// Fills rows; returns the last day that succeeded. Later rows are NaN.
int run(Character c, const Plan& r, int day, int step, double* outgoing) {
    const int row = day / step + 1;
    std::fill(outgoing, outgoing + static_cast<std::ptrdiff_t>(row) * kLabMetrics, std::numeric_limits<double>::quiet_NaN());
    Recorder q;
    q.write(c, outgoing);
    for (int d = 0; d < day; ++d) {
        const auto h = compose_day(c, r, P);
        q.before(c, h);
        const auto x = advance_day_fast(c, h.input, P);
        if (x != Error::None) { message = error_name(x); return d; }
        q.after(c);
        if ((d + 1) % step == 0) q.write(c, outgoing + static_cast<std::ptrdiff_t>((d + 1) / step) * kLabMetrics);
    }
    return day;
}
bool plausible(int phase, int day, int step) { if (phase >= 1 && phase <= 64 && day >= 0 && day <= 3660 && step >= 1) return true; message = "invalid input"; return false; }
Seed nth_seed(double seed, int i) { return Random(static_cast<Seed>(seed), Stream::Scenario, static_cast<std::uint64_t>(i)).bit(); }
}  // namespace

int lab_metric() { return kLabMetrics; }
int lab_phase() { return kNumbersPerPhase; }
int lab_reason() { return kReason; }
const char* lab_error() { return message.c_str(); }

int lab_track(const double* spec, const double* phase, int n, int day, int step, double seed, int mean, double* outgoing) {
    message.clear();
    if (!plausible(n, day, step)) return -1;
    const auto c = create_character(read_spec(spec, mean != 0), P, static_cast<Seed>(seed));
    if (!c.ok()) { message = c.field; return -1; }
    return run(c.value, read_plan(phase, n), day, step, outgoing);
}

int lab_many(const double* spec, const double* phase, int n, int day, int step, double seed, int person, double* outgoing) {
    message.clear();
    if (!plausible(n, day, step) || person < 1 || person > 1000) return -1;
    const auto s = read_spec(spec, false);
    const auto r = read_plan(phase, n);
    const auto size = static_cast<std::ptrdiff_t>(day / step + 1) * kLabMetrics;
    int done = 0;
    for (int i = 0; i < person; ++i) {
        const auto c = create_character(s, P, nth_seed(seed, i));
        if (!c.ok()) { message = c.field; return -1; }
        done += run(c.value, r, day, step, outgoing + i * size) == day;
    }
    return done;
}

int lab_why(const double* spec, const double* phase, int n, int from, int to, double seed, double* outgoing) {
    message.clear();
    std::fill(outgoing, outgoing + kReason, 0.0);
    if (!plausible(n, to, 1) || from < 0 || from > to) return -1;
    auto c = create_character(read_spec(spec, true), P, static_cast<Seed>(seed));
    if (!c.ok()) { message = c.field; return -1; }
    const auto r = read_plan(phase, n);
    double* muscle = outgoing + kMechanismCount;
    double* motion = muscle + kMuscleCount;
    const auto log = [&](int offset) {
        for (int g = 0; g < kLiftCount; ++g) { motion[4 * g + offset] = one_rm_kg(c.value, static_cast<Lift>(g), P); motion[4 * g + 2 + offset] = neural(c.value, static_cast<Lift>(g)); }
    };
    log(0);
    for (int d = 0; d < to; ++d) {
        if (d == from) log(0);
        const auto h = compose_day(c.value, r, P);
        if (d < from) { if (const auto x = advance_day_fast(c.value, h.input, P); x != Error::None) { message = error_name(x); return d; } continue; }
        const auto x = advance_day(c.value, h.input, P);
        if (!x.ok()) { message = error_name(x.error); log(1); return d; }
        for (const auto& a : x.value.reason) {
            outgoing[static_cast<int>(a.mechanism)] += a.delta;
            if (a.mechanism != Mechanism::hypertrophy && a.mechanism != Mechanism::muscle_loss) continue;
            for (std::size_t o = 0; o < kMuscle.size(); ++o) if (std::strcmp(kMuscle[o].id, a.object) == 0) muscle[o] += a.delta;
        }
    }
    if (from == to) log(0);
    log(1);
    return to;
}

const char* lab_fingerprint(int which) {
    static std::array<char, 17> text{};
    std::uint64_t h = 0;
    if (which == 0) h = ref::fingerprint(P);
    else {
        const std::array<double, kSpecLab> spec{1, 31, 165, 68, 0.31, 1};
        const std::array<double, 3 * kNumbersPerPhase> phase{0, 12, .75, 0, .5, 1.6, 0, 90, .7,  70, 0, .75, -500, .3, 1.2, 5.5, 0, .7,  140, 18, .8, 200, .6, 2, 8, 60, .9};
        std::vector<double> k(10 * 366 * kLabMetrics + kReason);
        lab_many(spec.data(), phase.data(), 3, 365, 1, 7, 10, k.data());
        lab_why(spec.data(), phase.data(), 3, 60, 200, 7, k.data() + 10 * 366 * kLabMetrics);
        for (double x : k) { std::uint64_t b = 0; std::memcpy(&b, &x, sizeof b); h = (h ^ b) * 0x100000001b3ULL; }
    }
    std::snprintf(text.data(), text.size(), "%016llx", static_cast<unsigned long long>(h));
    return text.data();
}
