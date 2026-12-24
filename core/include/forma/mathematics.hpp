// The project's own exp, log and pow, so results match on every platform to the last bit.
#pragma once

namespace forma {
double det_exp(double x);
double det_log(double x);
double det_pow(double a, double b);  // a >= 0
double det_sqrt(double x);               // MinGW's std::sqrt is sometimes one bit off without optimisation
inline double clamp(double x, double a, double b) { return x < a ? a : (x > b ? b : x); }
/// 0 at x<=a, 1 at x>=b, straight in between
inline double ramp(double x, double a, double b) { return clamp((x - a) / (b - a), 0, 1); }
inline double mix(double a, double b, double t) { return a + (b - a) * t; }
/// share of the distance covered in one day by a decay with time constant tau
inline double daily_share(double tau_days) { return 1 - det_exp(-1 / tau_days); }
}  // namespace forma
