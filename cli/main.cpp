// Command-line tool: endurance | hash | perf | run
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include "reference.hpp"
#include "forma/hypertrophy.hpp"
#include "forma/strength.hpp"
#include "forma/scenario.hpp"

using namespace forma;
using ref::random_day;
using ref::random_person;
namespace {
const Params P{};

/// Name of the violation, or nullptr. Called every day for every character.
const char* impossible(const Character& c) {
    const auto outside = [](const auto& v, double a, double b) { return std::any_of(v.begin(), v.end(), [&](double x) { return !(x >= a && x <= b); }); };
    if (outside(c.size, 1 - 1e-12, c.talent.muscle_ceiling)) return "muscle size outside 1..ceiling";
    if (outside(c.neural_fast, 0, 0.35) || outside(c.neural_slow, 0, 0.40)) return "skill component";
    if (outside(c.local_fatigue, 0, 1) || !(c.systemic_fatigue >= 0 && c.systemic_fatigue <= 1)) return "fatigue";
    if (outside(c.soreness, 0, 1) || outside(c.familiarity, 0, 1)) return "soreness";
    if (!(c.vo2max_l >= 0.9 * c.vo2_base_l && c.vo2max_l <= 3 * c.vo2_base_l)) return "vo2max";
    if (!(c.glycogen_kg >= 0 && c.glycogen_kg < 1.5)) return "glycogen";
    if (std::fabs(c.scale_kg - c.start_weight_kg) > 60) return "weight changed by more than 60 kg";
    if (!(ffmi(c, P) > 11 && ffmi(c, P) < 32)) return "FFMI outside 11..32";
    for (int g = 0; g < kLiftCount; ++g) if (const double x = one_rm_kg(c, static_cast<Lift>(g), P); !(x > 5 && x < 500)) return "1RM outside 5..500 kg";
    return nullptr;
}

int threads_plausible() { return std::max(1, static_cast<int>(std::thread::hardware_concurrency()) * 2 / 3); }
double seconds_since(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }

int endurance(int total, int year, bool forced) {
    std::atomic<long long> violation{0};
    std::mutex key;
    std::string example;
    Scenario s;
    s.day_count = 365 * year;
    s.spec = random_person;
    s.day = [&](const Character& c, std::uint64_t h, const Params& p) {
        if (const char* m = impossible(c)) {
            if (violation++ == 0) { const std::lock_guard<std::mutex> g(key); example = std::string(m) + ", seed " + std::to_string(c.seed) + ", day " + std::to_string(h); }
        }
        return random_day(c, h, p, forced);
    };
    const auto t = std::chrono::steady_clock::now();
    const auto r = run_scenario(s, total, 2026, P, threads_plausible());
    const double seconds = seconds_since(t);
    std::printf("behaviour %s: %d characters x %d years = %.1f million days in %.1f s\n", forced ? "forced" : "plausible", total, year, 365e-6 * year * total, seconds);
    std::printf("impossible values: %lld%s%s\n", violation.load(), example.empty() ? "" : "; first: ", example.c_str());
    int outside = 0;
    for (const auto& j : r.run) if (j.error != Error::None) {
        if (++outside <= 5) std::printf("  stopped: %s, day %llu, seed %llu, fat %.1f%%, weight %.1f kg\n", error_name(j.error),
                                     static_cast<unsigned long long>(j.stop_day), static_cast<unsigned long long>(j.end.seed), 100 * fat_share(j.end, P), j.end.scale_kg);
    }
    std::printf("stopped for leaving the model's range: %d\n", outside);
    const auto print = [&](const char* name, const std::function<double(const RunResult&)>& f) { std::printf("  %-22s min %8.2f  P5 %8.2f  median %8.2f  P95 %8.2f  max %8.2f\n", name, r.percentile(f, 0), r.percentile(f, .05), r.percentile(f, .5), r.percentile(f, .95), r.percentile(f, 1)); };
    print("weight (kg)", [](const RunResult& j) { return j.end.scale_kg; });
    print("weight change (kg)", [](const RunResult& j) { return j.end.scale_kg - j.start.scale_kg; });
    print("fat (%)", [](const RunResult& j) { return 100 * fat_share(j.end, P); });
    print("FFMI", [](const RunResult& j) { return ffmi(j.end, P); });
    print("squat 1RM (kg)", [](const RunResult& j) { return one_rm_kg(j.end, Lift::squat, P); });
    print("VO2max (ml/kg/min)", [](const RunResult& j) { return vo2max_ml_per_kg(j.end, P); });
    return violation == 0 && (forced || outside == 0) ? 0 : 1;
}

int hash() { std::printf("%016llx\n", static_cast<unsigned long long>(ref::fingerprint(P))); return 0; }

int perf() {
    Scenario s;
    s.day_count = 365 * 5;
    s.spec = random_person;
    s.day = [](const Character& c, std::uint64_t h, const Params& p) { return random_day(c, h, p, false); };
    const auto t = std::chrono::steady_clock::now();
    const auto r = run_scenario(s, 200, 1, P, 1);
    const double d = seconds_since(t);
    std::printf("200 characters x 5 years, one thread: %.2f s (%.2f microseconds per day); errors %d; one character %zu bytes\n", d, d * 1e6 / (200 * 365 * 5), r.error_count(), sizeof(Character));
    return d < 5 ? 0 : 1;
}

int run(int week) {   // a readable example: a beginner, three sessions a week
    CharacterSpec s;
    s.average_talent = true;
    Character c = create_character(s, P, 1).value;
    std::puts("week     scale      fat  trained muscle  squat 1RM  bench 1RM");
    for (int h = 0; h <= week * 7; ++h) {
        if (h % 28 == 0) std::printf("%6d  %8.1f kg  %4.1f%%  %+9.2f kg  %6.0f kg  %6.0f kg\n", h / 7, c.scale_kg, 100 * fat_share(c, P), trained_muscle_kg(c), one_rm_kg(c, Lift::squat, P), one_rm_kg(c, Lift::bench_press, P));
        DayInput d = ordinary_day(c, 0, P);
        if (h % 7 == 0 || h % 7 == 2 || h % 7 == 4) d.training = even_training(3, 0.75, 0.2, 60);
        const auto r = advance_day(c, d, P);
        if (!r.ok()) { std::printf("stopped: %s\n", error_name(r.error)); return 1; }
        if (h == week * 7) {
            std::puts("\nReasons for the last day's change (what moved the scale):");
            for (const auto& a : r.value.reason) if (std::strcmp(a.unit, "kg") == 0 && std::fabs(a.delta) >= 0.005) std::printf("  %+.3f kg  %-10s %s\n", a.delta, a.object, kMechanism[static_cast<std::size_t>(a.mechanism)].explanation);
        }
    }
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string p = argc > 1 ? argv[1] : "";
    const auto num = [&](int i, int default_) { return argc > i ? std::max(1, std::atoi(argv[i])) : default_; };
    if (p == "endurance") return endurance(num(2, 10000), num(3, 5), argc > 4 && std::string(argv[4]) == "forced");
    if (p == "hash") return hash();
    if (p == "perf") return perf();
    if (p == "run") return run(num(2, 52));
    std::puts("usage: forma endurance [characters] [years] [forced] | hash | perf | run [weeks]");
    return 2;
}
