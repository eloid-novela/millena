#pragma once

namespace millena
{
namespace exit_code
{
inline constexpr int ok = 0;
inline constexpr int error = 1;
inline constexpr int limit_reached = 2;
inline constexpr int usage = 64;
}

class App
{
public:
    int run(int argc, const char* const* argv);
};
}
