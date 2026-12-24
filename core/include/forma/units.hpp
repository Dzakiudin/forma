// Unit conversions and structural numbers. Model numbers do not belong here.
#pragma once
namespace forma {
inline constexpr double kMjPerKcal = 0.004184;
inline constexpr double kGramPerKg = 1000;
inline constexpr double kCmPerM = 100;
inline constexpr double kMlPerL = 1000;
inline constexpr double kMinutesPerHour = 60;
inline constexpr double kPercent = 100;
inline constexpr double kThousand = 1000;
inline constexpr int kDaysPerWeek = 7;
inline constexpr double kDaysPerYear = 365.25;
inline constexpr double kHoursPerDay = 24;
inline constexpr double kMinutesPerDay = 1440;
inline constexpr double kGravity = 9.80665;       // m/s2
inline constexpr double kTolerance = 1e-9;       // rounding to whole repetitions
inline constexpr int kBisectSteps = 60;        // enough for double precision
}  // namespace forma
