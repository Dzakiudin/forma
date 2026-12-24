#include "../../core/tests/framework.hpp"
#include <cstdio>
#include <cstring>
#include <string>
#include "../wasm/bridge.hpp"
static const double S[kSpecLab] = {0, 25, 175, 75, .20, 1};
struct F { double x[9] = {0, 10, .75, 0, .5, 1.6, 0, 0, .7}; };
static std::vector<double> track(const std::vector<F>& f, int day, int* end = nullptr, const double* s = S) {
    std::vector<double> k(static_cast<std::size_t>((day + 1) * kLabMetrics)); const int n = lab_track(s, f[0].x, int(f.size()), day, 1, 1, 1, k.data()); if (end) *end = n; return k;
}
static double in_(const std::vector<double>& k, int day, int m) { return k[static_cast<std::size_t>(day * kLabMetrics + m)]; }
TEST(rewinding_then_branching_keeps_the_same_past) {
    F a, b; b.x[0] = 50; b.x[1] = 0; const auto straight = track({a}, 100), branch = track({a, b}, 100);
    CHECK(std::memcmp(straight.data(), branch.data(), 51 * kLabMetrics * sizeof(double)) == 0);
    CHECK(in_(straight, 100, mMuscleKg) > in_(branch, 100, mMuscleKg));
}
TEST(reasons_explain_the_whole_scale_change) {
    F a; a.x[3] = -400; a.x[4] = .3; const auto k = track({a}, 90); std::vector<double> m(static_cast<std::size_t>(lab_reason())); CHECK(lab_why(S, a.x, 1, 20, 90, 1, m.data()) == 90);
    double kg = 0; for (int i : {0, 1, 2, 3, 6, 7, 8, 9}) kg += m[static_cast<std::size_t>(i)];   // mechanisms measured in kg
    NEAR(kg, in_(k, 90, mScale) - in_(k, 20, mScale), 1e-9);
    const auto g = [&](int i) { return m[static_cast<std::size_t>(16 + 21 + i)]; };
    NEAR(g(1) + g(5) + g(9), in_(k, 90, mStrength), 1e-9); NEAR(g(0) + g(4) + g(8), in_(k, 20, mStrength), 1e-9);
}
TEST(rejected_characters_and_model_stops_give_messages) {
    int n = 0; const double muda[] = {0, 17, 175, 75, .2, 1}; track({F{}}, 5, &n, muda); CHECK(n == -1); CHECK(std::strlen(lab_error()) > 0);
    F banjir; banjir.x[3] = 6000; const auto k = track({banjir}, 3000, &n); CHECK(n > 0 && n < 3000); CHECK(std::strlen(lab_error()) > 0); CHECK(std::isnan(in_(k, 3000, mFat))); CHECK(!std::isnan(in_(k, n, mFat)));
    double one = 0; CHECK(lab_track(S, F{}.x, 0, 5, 1, 1, 1, &one) == -1); CHECK(lab_many(S, F{}.x, 1, 5, 1, 1, 0, &one) == -1);
}
TEST(fingerprint_radius) { const std::string a = lab_fingerprint(0), b = lab_fingerprint(1); std::printf("fingerprint %s %s\n", a.c_str(), b.c_str()); }
