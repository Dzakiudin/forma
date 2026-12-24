#include "forma/random.hpp"
#include <bit>
#include "forma/mathematics.hpp"

namespace forma {
namespace {
std::uint64_t splitmix(std::uint64_t& x) {
    x += 0x9e3779b97f4a7c15ULL;
    std::uint64_t z = x;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
}  // namespace

Random::Random(Seed seed, Stream stream, std::uint64_t day) {
    std::uint64_t x = seed;
    std::uint64_t mix1 = splitmix(x) ^ static_cast<std::uint64_t>(stream);
    std::uint64_t mix2 = splitmix(mix1) ^ day;
    for (auto& s : s_) s = splitmix(mix2);
}

std::uint64_t Random::bit() {
    const std::uint64_t result = std::rotl(s_[1] * 5, 7) * 9, t = s_[1] << 17;
    s_[2] ^= s_[0]; s_[3] ^= s_[1]; s_[1] ^= s_[2]; s_[0] ^= s_[3];
    s_[2] ^= t; s_[3] = std::rotl(s_[3], 45);
    return result;
}

double Random::uniform() { return static_cast<double>(bit() >> 11) * 0x1p-53; }

double Random::normal(double mean, double sd) {
    double u = 0, q = 0;
    do {
        u = 2 * uniform() - 1;
        const double v = 2 * uniform() - 1;
        q = u * u + v * v;
    } while (q >= 1 || q == 0);
    return mean + sd * u * det_sqrt(-2 * det_log(q) / q);
}
}  // namespace forma
