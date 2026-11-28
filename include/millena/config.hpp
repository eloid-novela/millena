#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace millena
{
enum class Period
{
    daily,
    weekly,
    monthly,
};

Period parse_period(const std::string& value);
std::string to_string(Period period);

// Linux limits interface names to IFNAMSIZ - 1 characters.
inline constexpr std::size_t max_interface_name_length = 15;

struct Config
{
    std::uint64_t limit_bytes;
    Period period;
    std::string interface;
    std::uint32_t poll_interval_seconds;
    // Relative paths are resolved against the configuration file's directory by load().
    std::filesystem::path state_file;

    static Config load(const std::filesystem::path& path);
    static Config parse(const std::string& json_text);
};
}
