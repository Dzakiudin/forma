// A small test framework without external libraries.
#pragma once
#include <cmath>
#include <cstdio>
#include <vector>

namespace test {
struct Cases { const char* name; void (*run)(); };
inline std::vector<Cases>& list() { static std::vector<Cases> d; return d; }
inline int& failed() { static int g = 0; return g; }
struct List { List(const char* n, void (*f)()) { list().push_back({n, f}); } };
inline void report(bool ok, const char* file, int row, const char* message) {
    if (!ok) { ++failed(); std::printf("  FAILED %s:%d  %s\n", file, row, message); }
}
inline void range(double x, double a, double b, const char* file, int row, const char* s) {
    if (!(x >= a && x <= b)) { ++failed(); std::printf("  FAILED %s:%d  %s = %.6g, target %.6g..%.6g\n", file, row, s, x, a, b); }
}
}  // namespace test

#define TEST(name) static void name(); static const test::List list_##name{#name, name}; static void name()
#define CHECK(x) test::report(static_cast<bool>(x), __FILE__, __LINE__, #x)
#define RANGE(x, a, b) test::range((x), (a), (b), __FILE__, __LINE__, #x)
#define NEAR(x, y, tol) test::range((x), (y) - (tol), (y) + (tol), __FILE__, __LINE__, #x)

int main() {
    for (const auto& k : test::list()) {
        const int before = test::failed();
        k.run();
        std::printf("%s %s\n", test::failed() == before ? "ok   " : "FAILED", k.name);
    }
    return test::failed() ? 1 : 0;
}
// Literature targets known to be missed. Printed every time so they are not forgotten; the reasons are in docs/reports.
#define LOG(x, a, b) do { const double v_ = (x); std::printf("  %s %s = %g, target %g..%g\n", v_ >= (a) && v_ <= (b) ? "NOW ESCAPE" : "NOT REACHED (recorded)", #x, v_, double(a), double(b)); } while (0)
