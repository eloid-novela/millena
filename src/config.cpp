#include <millena/config.hpp>

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace millena
{
namespace
{
constexpr double bytes_per_gigabyte = 1e9;
// Stay clearly below 2^64 so the conversion to std::uint64_t is well defined.
constexpr double max_limit_bytes = 1.8e19;
constexpr std::uint64_t max_poll_interval_seconds = 86'400;
constexpr const char* default_state_file = "/var/lib/millena/state.json";

const nlohmann::json& require(const nlohmann::json& json, const char* key)
{
    const auto it = json.find(key);
    if (it == json.end())
    {
        throw std::runtime_error(std::string("Missing configuration field: ") + key);
    }
    return *it;
}

std::string require_string(const nlohmann::json& json, const char* key)
{
    const auto& value = require(json, key);
    if (!value.is_string())
    {
        throw std::runtime_error(std::string(key) + " must be a string");
    }
    return value.get<std::string>();
}

std::uint64_t parse_limit_bytes(const nlohmann::json& json)
{
    const auto& value = require(json, "limit_gb");
    if (!value.is_number())
    {
        throw std::runtime_error("limit_gb must be a number");
    }

    const double bytes = std::round(value.get<double>() * bytes_per_gigabyte);
    if (!std::isfinite(bytes) || bytes < 1)
    {
        throw std::runtime_error("limit_gb must be greater than zero");
    }
    if (bytes > max_limit_bytes)
    {
        throw std::runtime_error("limit_gb is too large");
    }
    return static_cast<std::uint64_t>(bytes);
}

std::uint32_t parse_poll_interval(const nlohmann::json& json)
{
    const auto& value = require(json, "poll_interval_seconds");
    // Positive integer literals are parsed as unsigned; 1.2 or -5 are rejected here.
    if (!value.is_number_unsigned())
    {
        throw std::runtime_error("poll_interval_seconds must be a positive integer");
    }

    const auto seconds = value.get<std::uint64_t>();
    if (seconds == 0 || seconds > max_poll_interval_seconds)
    {
        throw std::runtime_error("poll_interval_seconds must be between 1 and 86400");
    }
    return static_cast<std::uint32_t>(seconds);
}

void validate_interface(const std::string& name)
{
    if (name.empty())
    {
        throw std::runtime_error("interface must not be empty");
    }
    if (name.size() > max_interface_name_length)
    {
        throw std::runtime_error(
            "interface name is longer than 15 characters: " + name);
    }
    // The name becomes part of a /sys path, so it must not escape the directory.
    if (name == "." || name == ".." || name.find_first_of("/: \t\n") != std::string::npos)
    {
        throw std::runtime_error("interface name contains invalid characters: " + name);
    }
}
}

Period parse_period(const std::string& value)
{
    if (value == "daily")
    {
        return Period::daily;
    }
    if (value == "weekly")
    {
        return Period::weekly;
    }
    if (value == "monthly")
    {
        return Period::monthly;
    }
    throw std::runtime_error("period must be daily, weekly, or monthly");
}

std::string to_string(Period period)
{
    switch (period)
    {
    case Period::daily:
        return "daily";
    case Period::weekly:
        return "weekly";
    case Period::monthly:
        return "monthly";
    }
    return "unknown";
}

Config Config::parse(const std::string& json_text)
{
    nlohmann::json json;
    try
    {
        json = nlohmann::json::parse(json_text);
    }
    catch (const nlohmann::json::parse_error& error)
    {
        throw std::runtime_error(std::string("Invalid configuration JSON: ") + error.what());
    }
    if (!json.is_object())
    {
        throw std::runtime_error("Configuration must be a JSON object");
    }

    std::filesystem::path state_file = default_state_file;
    if (const auto it = json.find("state_file"); it != json.end())
    {
        if (!it->is_string() || it->get<std::string>().empty())
        {
            throw std::runtime_error("state_file must be a non-empty string");
        }
        state_file = it->get<std::string>();
    }

    Config config{
        .limit_bytes = parse_limit_bytes(json),
        .period = parse_period(require_string(json, "period")),
        .interface = require_string(json, "interface"),
        .poll_interval_seconds = parse_poll_interval(json),
        .state_file = std::move(state_file),
    };
    validate_interface(config.interface);
    return config;
}

Config Config::load(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
    {
        throw std::runtime_error("Cannot open configuration file: " + path.string());
    }
    std::ostringstream content;
    content << file.rdbuf();

    Config config = parse(content.str());
    if (config.state_file.is_relative())
    {
        config.state_file = path.parent_path() / config.state_file;
    }
    return config;
}
}
