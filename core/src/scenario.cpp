// Mass runs. Every character has its own seed, so splitting work across threads does not change results.
#include "forma/scenario.hpp"
#include <algorithm>
#include <atomic>
#include <thread>
#include "forma/mathematics.hpp"

namespace forma {

MonteCarloResult run_scenario(const Scenario& s, int runs, Seed seed, const Params& p, int threads) {
    MonteCarloResult h;
    h.run.resize(static_cast<std::size_t>(std::max(0, runs)));
    std::atomic<std::size_t> next{0};
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
    threads = 1;   // browser: several Web Workers share the work
#endif
    const auto work = [&] {
        for (std::size_t i = next++; i < h.run.size(); i = next++) {
            const Seed b = Random(seed, Stream::Scenario, i).bit();
            RunResult& j = h.run[i];
            const auto created = create_character(s.spec(b), p, b);
            j.error = created.error;
            if (!created.ok()) continue;
            j.start = j.end = created.value;
            for (int d = 0; d < s.day_count && j.error == Error::None; ++d)
                j.error = advance_day_fast(j.end, s.day(j.end, j.end.day, p), p);
            j.stop_day = j.end.day;
        }
    };
    std::vector<std::thread> worker;
    for (int u = 1; u < threads; ++u) worker.emplace_back(work);
    work();
    for (auto& t : worker) t.join();
    return h;
}

int MonteCarloResult::error_count() const {
    return static_cast<int>(std::count_if(run.begin(), run.end(), [](const RunResult& j) { return j.error != Error::None; }));
}
double MonteCarloResult::mean(const std::function<double(const RunResult&)>& f) const {
    double x = 0;
    for (const auto& j : run) x += f(j);
    return run.empty() ? 0 : x / static_cast<double>(run.size());
}
double MonteCarloResult::sd(const std::function<double(const RunResult&)>& f) const {
    const double r = mean(f);
    double x = 0;
    for (const auto& j : run) x += (f(j) - r) * (f(j) - r);
    return run.empty() ? 0 : det_sqrt(x / static_cast<double>(run.size()));
}
double MonteCarloResult::percentile(const std::function<double(const RunResult&)>& f, double q) const {
    if (run.empty()) return 0;
    std::vector<double> v;
    for (const auto& j : run) v.push_back(f(j));
    std::sort(v.begin(), v.end());
    return v[static_cast<std::size_t>(std::clamp(q, 0.0, 1.0) * static_cast<double>(v.size() - 1))];
}

}  // namespace forma
