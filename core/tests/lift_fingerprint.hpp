// One fixed squat set reduced to a single number. Every compiler, and the game itself, must get the same one.
#pragma once
#include <bit>
#include "forma/lift.hpp"
#include "forma/mathematics.hpp"

namespace forma {
inline constexpr std::uint64_t kLiftFingerprint = 0x7c568f4e5ac4f634ULL;
inline std::uint64_t lift_fingerprint(const Params& p) {
    LiftSetup u;
    u.frame = {178, 80, {1.02, 0.99, 1.01}};
    u.load_kg = 100; u.one_rm_kg = 120; u.possible_repetitions = 7.4; u.seed = 11;
    LiftState s = begin_lift(u, p).value;
    std::uint64_t hash = 0xcbf29ce484222325ULL;
    for (int i = 0; i < 40 * kLiftStepsPerSecond && s.phase != LiftPhase::failed; ++i) {
        const bool down = s.phase == LiftPhase::standing || (s.phase == LiftPhase::lowering && s.height_m > 0.02);
        step_lift(s, {down ? 0.0 : 1.0, down ? 1.0 : 0.0, clamp(-60 * (s.sway_m + s.sway_speed / 3), -1, 1), s.phase == LiftPhase::standing || i % 5 != 0, false}, p);
        for (double x : {s.height_m, s.speed, s.sway_m, s.effort}) hash = (hash ^ std::bit_cast<std::uint64_t>(x)) * 0x100000001b3ULL;
    }
    return hash ^ static_cast<std::uint64_t>(s.repetitions);
}
}  // namespace forma
