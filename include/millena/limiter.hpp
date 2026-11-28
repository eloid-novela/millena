#pragma once

#include "config.hpp"
#include "stats_source.hpp"
#include "usage_state.hpp"

#include <cstdint>
#include <optional>

namespace millena
{
struct UsageStatus
{
    std::uint64_t used_bytes;
    std::uint64_t limit_bytes;
    std::int64_t period_start;
    bool limit_reached;
    bool new_period;
};

class Limiter
{
public:
    Limiter(const Config& config, const StatsSource& stats, const StateStore& store);

    // Takes a new sample, accounts the traffic since the previous one and persists the result.
    UsageStatus update(std::int64_t now);

    bool disabled_by_millena() const;
    void set_disabled_by_millena(bool value);

private:
    Config config_;
    const StatsSource& stats_;
    const StateStore& store_;
    std::optional<UsageState> state_;
};
}
