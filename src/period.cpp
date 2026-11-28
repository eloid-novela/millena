#include <millena/period.hpp>

#include <ctime>
#include <stdexcept>

namespace millena
{
std::int64_t period_start(Period period, std::int64_t now)
{
    const auto now_time = static_cast<std::time_t>(now);
    std::tm local{};
    if (::localtime_r(&now_time, &local) == nullptr)
    {
        throw std::runtime_error("Cannot convert the current time to local time");
    }

    local.tm_hour = 0;
    local.tm_min = 0;
    local.tm_sec = 0;
    switch (period)
    {
    case Period::daily:
        break;
    case Period::weekly:
        // tm_wday: 0 = Sunday. mktime normalises a negative/zero day across month boundaries.
        local.tm_mday -= (local.tm_wday + 6) % 7;
        break;
    case Period::monthly:
        local.tm_mday = 1;
        break;
    }
    local.tm_isdst = -1;

    const std::time_t start = std::mktime(&local);
    if (start == static_cast<std::time_t>(-1))
    {
        throw std::runtime_error("Cannot compute the start of the current period");
    }
    return start;
}
}
