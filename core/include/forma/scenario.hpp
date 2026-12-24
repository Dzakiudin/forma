// Runs many characters at once. Results do not depend on the number of threads.
#pragma once
#include <functional>
#include <vector>
#include "forma/day.hpp"

namespace forma {

struct Scenario {
    std::function<CharacterSpec(Seed)> spec;                                             // one character per seed
    std::function<DayInput(const Character&, std::uint64_t day, const Params&)> day;    // what happens on that day
    int day_count = 0;
};

struct RunResult {
    Character start{}, end{};
    Error error = Error::None;
    std::uint64_t stop_day = 0;
};

struct MonteCarloResult {
    std::vector<RunResult> run;
    [[nodiscard]] double mean(const std::function<double(const RunResult&)>& f) const;
    [[nodiscard]] double sd(const std::function<double(const RunResult&)>& f) const;
    [[nodiscard]] double percentile(const std::function<double(const RunResult&)>& f, double q) const;
    [[nodiscard]] int error_count() const;
};

MonteCarloResult run_scenario(const Scenario& s, int runs, Seed seed, const Params& p, int threads = 1);

}  // namespace forma
