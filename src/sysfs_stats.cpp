#include <millena/sysfs_stats.hpp>

#include <fstream>
#include <stdexcept>
#include <utility>

namespace millena
{
namespace
{
std::string read_line(const std::filesystem::path& path)
{
    std::ifstream file(path);
    std::string line;
    if (!file || !std::getline(file, line))
    {
        throw std::runtime_error("Cannot read " + path.string());
    }
    return line;
}

std::uint64_t read_counter(const std::filesystem::path& path)
{
    const auto text = read_line(path);
    try
    {
        std::size_t consumed = 0;
        const auto value = std::stoull(text, &consumed);
        if (consumed == text.size())
        {
            return value;
        }
    }
    catch (const std::logic_error&)
    {
    }
    throw std::runtime_error("Invalid counter value in " + path.string() + ": " + text);
}
}

SysfsStats::SysfsStats(
    std::string interface_name,
    std::filesystem::path sysfs_net_root,
    std::filesystem::path boot_id_path)
    : interface_(std::move(interface_name)),
      sysfs_net_root_(std::move(sysfs_net_root)),
      boot_id_path_(std::move(boot_id_path))
{
}

Sample SysfsStats::sample() const
{
    const auto directory = sysfs_net_root_ / interface_;
    const auto received = read_counter(directory / "statistics" / "rx_bytes");
    const auto transmitted = read_counter(directory / "statistics" / "tx_bytes");

    // Counters restart from zero after a reboot (new boot id) or when the
    // interface is re-created (new ifindex).
    const auto generation = read_line(boot_id_path_) + "/" + read_line(directory / "ifindex");

    return Sample{.bytes = received + transmitted, .generation = generation};
}
}
