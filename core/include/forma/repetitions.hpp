// Relation between load and maximum repetitions (STR-05).
#pragma once
#include "forma/data_gen.hpp"

namespace forma {
/// Table points; the values are in data/params/repetitions.json (rep_*_90, rep_*_80, and so on).
inline constexpr double kLoadPoints[] = {1.0, 0.9, 0.8, 0.7, 0.5, 0.3};
inline constexpr int kPointCount = 6;
inline constexpr double kSmallestLoad = 0.05;
double repetitions_mean(RepCurve k, double fraction_1rm, const Params& p);
double repetitions_sd(double fraction_1rm, const Params& p);
/// Maximum repetitions for one person; z = individual offset in standard deviations.
double repetition_max(RepCurve k, double fraction_1rm, double z, const Params& p);
/// Fraction of 1RM that allows a given repetition maximum (inverse of repetition_max).
double fraction_for_repetitions(RepCurve k, double repetitions, double z, const Params& p);
}  // namespace forma
