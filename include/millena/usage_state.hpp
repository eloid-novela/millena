#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace millena
{
// Usage accounted in the current period, persisted between runs and reboots.
struct UsageState
{
    std::int64_t period_start = 0;
    std::uint64_t used_bytes = 0;
    std::uint64_t last_counter = 0;
    std::string generation;
    bool disabled_by_millena = false;
};

class StateStore
{
public:
    explicit StateStore(std::filesystem::path path);

    std::optional<UsageState> load() const;
    // Writes atomically (temporary file + rename).
    void save(const UsageState& state) const;

private:
    std::filesystem::path path_;
};
}
