#include <millena/usage_state.hpp>

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <utility>

namespace millena
{
namespace
{
constexpr int state_format_version = 1;
}

StateStore::StateStore(std::filesystem::path path)
    : path_(std::move(path))
{
}

std::optional<UsageState> StateStore::load() const
{
    std::error_code error;
    if (!std::filesystem::exists(path_, error))
    {
        return std::nullopt;
    }

    std::ifstream file(path_);
    if (!file)
    {
        throw std::runtime_error("Cannot open state file: " + path_.string());
    }

    try
    {
        const auto json = nlohmann::json::parse(file);
        if (json.at("version").get<int>() != state_format_version)
        {
            throw std::runtime_error("unsupported version");
        }
        return UsageState{
            .period_start = json.at("period_start").get<std::int64_t>(),
            .used_bytes = json.at("used_bytes").get<std::uint64_t>(),
            .last_counter = json.at("last_counter").get<std::uint64_t>(),
            .generation = json.at("generation").get<std::string>(),
            .disabled_by_millena = json.at("disabled_by_millena").get<bool>(),
        };
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(
            "Invalid state file " + path_.string() + " (" + error.what() +
            "); delete it to start counting from zero");
    }
}

void StateStore::save(const UsageState& state) const
{
    const nlohmann::json json = {
        {"version", state_format_version},
        {"period_start", state.period_start},
        {"used_bytes", state.used_bytes},
        {"last_counter", state.last_counter},
        {"generation", state.generation},
        {"disabled_by_millena", state.disabled_by_millena},
    };

    if (path_.has_parent_path())
    {
        std::filesystem::create_directories(path_.parent_path());
    }

    auto temporary = path_;
    temporary += ".tmp";
    {
        std::ofstream file(temporary, std::ios::trunc);
        file << json.dump(2) << '\n';
        file.flush();
        if (!file)
        {
            throw std::runtime_error("Cannot write state file: " + temporary.string());
        }
    }
    std::filesystem::rename(temporary, path_);
}
}
