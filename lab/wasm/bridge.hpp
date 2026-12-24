// C interface between the core and FORMA Lab. All data are double arrays so JavaScript can read them easily.
#pragma once
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define LAB_EXPORT extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define LAB_EXPORT extern "C"
#endif

// Same order as METRICS in lab/src/engine.ts; the Lab tests check it.
enum LabMetric { mWeight, mScale, mFat, mLean, mMuscleKg, mMusclePercent, mStrength, mVo2, mFatigue, mInjury, mHours, mHeld, mIntake, mMeasuredMuscle, mGlycogenWater, mGutFluid, mSquat, kLabMetrics };
inline constexpr int kSpecLab = 6;          // sex, age, height, weight, fat, activity

LAB_EXPORT int lab_metric();
LAB_EXPORT int lab_phase();
LAB_EXPORT int lab_reason();
/// One character. Writes rows 0, step, 2*step, ... Returns the last day that succeeded, or -1 when the character is rejected.
LAB_EXPORT int lab_track(const double* spec, const double* phase, int phase_count, int day, int step, double seed, int average_talent, double* outgoing);
/// Many characters with the same body and different talent. Output order: person, row, metric. A failed one holds NaN from the day it failed.
LAB_EXPORT int lab_many(const double* spec, const double* phase, int phase_count, int day, int step, double seed, int person, double* outgoing);
/// Reasons for the change from day `from` to `to`: sums per mechanism, per muscle, then per lift (1RM at start, 1RM at end, skill at start, skill at end).
LAB_EXPORT int lab_why(const double* spec, const double* phase, int phase_count, int from, int to, double seed, double* outgoing);
LAB_EXPORT const char* lab_error();
LAB_EXPORT const char* lab_fingerprint(int which); // 0 = core reference, 1 = Lab path
