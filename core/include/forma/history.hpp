// Rewind: stores every day's input and periodic snapshots, then recomputes any day.
#pragma once
#include <vector>
#include "forma/day.hpp"

namespace forma {
class History {
public:
    History(const Character& start, const Params& p, std::uint64_t snapshot_interval = 30);
    Result<DayReport> advance(const DayInput& in);
    [[nodiscard]] const Character& now() const { return now_; }
    [[nodiscard]] Result<Character> to_day(std::uint64_t day) const;   // does not change the history
    Error rewind(std::uint64_t day);                                   // cuts the history after that day
private:
    Params p_;
    std::uint64_t interval_;
    Character now_;
    std::vector<Character> snapshot_;
    std::vector<DayInput> input_;
};
}  // namespace forma
