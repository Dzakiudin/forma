#include "framework.hpp"
#include <algorithm>
#include <limits>
#include "forma/random.hpp"
#include "forma/result.hpp"
#include "forma/mathematics.hpp"
using namespace forma;

static double relative_error(double a, double b) { return b == 0 ? std::fabs(a) : std::fabs(a / b - 1); }

TEST(det_exp_matches_std) {
    double max = 0;
    for (double x = -700; x <= 700; x += 0.137) max = std::max(max, relative_error(det_exp(x), std::exp(x)));
    RANGE(max, 0, 1e-14);
    CHECK(det_exp(0) == 1.0 && det_exp(-800) == 0.0 && std::isinf(det_exp(800)));
}
TEST(det_log_matches_std) {
    double max = 0;
    for (double x = 1e-300; x < 1e300; x *= 1.913) max = std::max(max, relative_error(det_log(x), std::log(x)));
    for (double x = 0.5; x < 2; x += 0.00137) max = std::max(max, std::fabs(det_log(x) - std::log(x)));
    RANGE(max, 0, 1e-14);
    CHECK(det_log(1) == 0.0 && std::isnan(det_log(-1)) && std::isinf(det_log(0)));
}
TEST(det_pow_matches_std) {
    double max = 0;
    for (double a = 0.01; a < 50; a *= 1.31)
        for (double b = -3; b <= 3; b += 0.37) max = std::max(max, relative_error(det_pow(a, b), std::pow(a, b)));
    RANGE(max, 0, 1e-13);
    CHECK(det_pow(0, 2) == 0.0 && det_pow(5, 0) == 1.0);
}
TEST(det_sqrt_rounds_exactly) {  // remainder computed with fma; the nearest neighbour must not be closer
    Random a(5, Stream::Measure); int wrong = 0;
    for (int i = 0; i < 200000; ++i) {
        const double x = 1 + 3 * a.uniform(), r = det_sqrt(x), e = std::fabs(std::fma(r, r, -x));
        for (double t : {std::nextafter(r, 0.0), std::nextafter(r, 9.0)}) wrong += std::fabs(std::fma(t, t, -x)) < e;
    }
    CHECK(wrong == 0); CHECK(det_sqrt(0) == 0 && det_sqrt(9) == 3);
}
TEST(det_exp_rejects_nan) { CHECK(std::isnan(det_exp(std::numeric_limits<double>::quiet_NaN()))); }
TEST(random_is_reproducible) {
    Random a(42, Stream::Talent, 3), b(42, Stream::Talent, 3), c(42, Stream::Talent, 4), d(43, Stream::Talent, 3);
    bool same = true, diff = false;
    for (int i = 0; i < 1000; ++i) {
        const auto x = a.bit();
        same = same && x == b.bit();
        diff = diff || (x != c.bit() && x != d.bit());
    }
    CHECK(same); CHECK(diff);
}
TEST(random_streams_are_uncorrelated) {
    Random a(7, Stream::Talent), b(7, Stream::Fluid);
    double sxy = 0; const int n = 200000;
    for (int i = 0; i < n; ++i) sxy += (a.uniform() - 0.5) * (b.uniform() - 0.5);
    NEAR(sxy / n * 12, 0, 0.01);
}
TEST(normal_has_correct_mean_and_spread) {
    Random a(9, Stream::Talent); double s = 0, s2 = 0; int tail = 0; const int n = 200000;
    for (int i = 0; i < n; ++i) { const double x = a.normal(10, 2); s += x; s2 += x * x; tail += x > 14 ? 1 : 0; }
    const double r = s / n;
    NEAR(r, 10, 0.02); NEAR(std::sqrt(s2 / n - r * r), 2, 0.02); NEAR(double(tail) / n, 0.02275, 0.0015);
}
TEST(result_carries_error) {
    const Result<int> a{5, Error::None, ""}, b = failed<int>(Error::InvalidInput, "sleep_hours");
    CHECK(a.ok() && a.value == 5 && !b.ok());
    CHECK(error_name(b.error)[0] != '\0');
}
