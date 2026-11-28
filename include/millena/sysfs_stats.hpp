#pragma once

#include "stats_source.hpp"

#include <filesystem>
#include <string>

namespace millena
{
// Reads rx/tx counters from /sys/class/net/<interface>/statistics.
class SysfsStats : public StatsSource
{
public:
    explicit SysfsStats(
        std::string interface_name,
        std::filesystem::path sysfs_net_root = "/sys/class/net",
        std::filesystem::path boot_id_path = "/proc/sys/kernel/random/boot_id");

    Sample sample() const override;

private:
    std::string interface_;
    std::filesystem::path sysfs_net_root_;
    std::filesystem::path boot_id_path_;
};
}
