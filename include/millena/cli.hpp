#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>

namespace millena
{
struct Options
{
    std::filesystem::path config_path;
    bool once = false;
    bool show_help = false;
    bool show_version = false;
};

class UsageError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

Options parse_arguments(int argc, const char* const* argv);
std::string usage();
std::string_view version();
}
