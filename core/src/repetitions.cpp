// Repetition table STR-05: linear interpolation on the logarithm of repetitions.
#include "forma/repetitions.hpp"
#include <algorithm>
#include <array>
#include "forma/mathematics.hpp"
#include "forma/units.hpp"

namespace forma {
namespace {
std::array<double, kPointCount> table(RepCurve k, const Params& p) {
    switch (k) {
        case RepCurve::bench: return {1, p.rep_bench_90, p.rep_bench_80, p.rep_bench_70, p.rep_bench_50, p.rep_bench_30};
        case RepCurve::legpress: return {1, p.rep_legpress_90, p.rep_legpress_80, p.rep_legpress_70, p.rep_legpress_50, p.rep_legpress_30};
        case RepCurve::general: break;
    }
    return {1, p.rep_general_90, p.rep_general_80, p.rep_general_70, p.rep_general_50, p.rep_general_30};
}
constexpr double kF80 = kLoadPoints[2];                 // the SD is known at 80% and 60%
constexpr double kF60 = 2 * kLoadPoints[2] - kLoadPoints[0];
}  // namespace

double repetitions_mean(RepCurve k, double f, const Params& p) {
    f = clamp(f, kSmallestLoad, 1);
    const auto t = table(k, p);
    std::size_t i = 1;                                  // segment [i-1, i]; the last segment extends to light loads
    while (i + 1 < t.size() && f < kLoadPoints[i]) ++i;
    const double x = (kLoadPoints[i - 1] - f) / (kLoadPoints[i - 1] - kLoadPoints[i]);
    return det_exp(mix(det_log(t[i - 1]), det_log(t[i]), x));
}

double repetitions_sd(double f, const Params& p) {
    f = clamp(f, kSmallestLoad, 1);
    const double sd = p.rep_sd_80 * det_exp((kF80 - f) / (kF80 - kF60) * det_log(p.rep_sd_60 / p.rep_sd_80));
    return sd * std::min(1.0, (1 - f) / (1 - kF80));    // by definition everyone can do 1 repetition at 1RM
}

double repetition_max(RepCurve k, double f, double z, const Params& p) {
    return std::max(1.0, repetitions_mean(k, f, p) + z * repetitions_sd(f, p));
}

double fraction_for_repetitions(RepCurve k, double repetitions, double z, const Params& p) {
    double a = kSmallestLoad, b = 1;
    for (int i = 0; i < kBisectSteps; ++i) {
        const double t = (a + b) / 2;
        (repetition_max(k, t, z, p) > repetitions ? a : b) = t;
    }
    return (a + b) / 2;
}
}  // namespace forma
