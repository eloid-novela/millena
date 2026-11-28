#pragma once

#include "config.hpp"

#include <cstdint>

namespace millena
{
// Start of the period containing `now` (Unix seconds), at local midnight.
// Weeks start on Monday; months on the 1st.
std::int64_t period_start(Period period, std::int64_t now);
}
