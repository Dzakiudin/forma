// Rewind through periodic snapshots and an exactly identical recomputation.
#include "forma/history.hpp"
#include <algorithm>

namespace forma {

History::History(const Character& start, const Params& p, std::uint64_t distance) : p_(p), interval_(std::max<std::uint64_t>(1, distance)), now_(start), snapshot_{start} {}

Result<DayReport> History::advance(const DayInput& in) {
    auto r = advance_day(now_, in, p_);
    if (!r.ok()) return r;
    input_.push_back(in);
    if (input_.size() % interval_ == 0) snapshot_.push_back(now_);
    return r;
}

Result<Character> History::to_day(std::uint64_t day) const {
    const auto start = snapshot_.front().day;
    if (day < start || day - start > input_.size()) return failed<Character>(Error::InvalidInput, "day");
    const auto n = day - start;
    Character c = snapshot_[static_cast<std::size_t>(n / interval_)];
    for (auto i = n / interval_ * interval_; i < n; ++i)
        if (const auto g = advance_day_fast(c, input_[static_cast<std::size_t>(i)], p_); g != Error::None) return failed<Character>(g, "day");
    return {c, Error::None, ""};
}

Error History::rewind(std::uint64_t day) {
    const auto r = to_day(day);
    if (!r.ok()) return r.error;
    const auto n = day - snapshot_.front().day;
    now_ = r.value;
    input_.resize(static_cast<std::size_t>(n));
    snapshot_.resize(static_cast<std::size_t>(n / interval_ + 1));
    return Error::None;
}

}  // namespace forma
