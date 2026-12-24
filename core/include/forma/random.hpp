// Our own random numbers: explicit seed, one stream per subsystem, reproducible for any day.
#pragma once
#include <array>
#include <cstdint>

namespace forma {

using Seed = std::uint64_t;
enum class Stream : std::uint64_t { Talent = 1, Fluid, Device, Injury, Scenario, Measure };

class Random {  // xoshiro256**, seeded through splitmix64
public:
    Random(Seed seed, Stream stream, std::uint64_t day = 0);
    std::uint64_t bit();
    double uniform();                       // [0, 1)
    double normal(double mean, double sd);  // Marsaglia polar method
private:
    std::array<std::uint64_t, 4> s_{};
};

}  // namespace forma
