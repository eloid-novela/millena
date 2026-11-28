#pragma once

#include <cstdint>
#include <string>

namespace millena
{
// One reading of an interface's cumulative byte counters.
struct Sample
{
    std::uint64_t bytes = 0;
    // Changes whenever the counters may have restarted from zero
    // (reboot, interface removed and re-created).
    std::string generation;
};

class StatsSource
{
public:
    virtual ~StatsSource() = default;
    virtual Sample sample() const = 0;
};
}
