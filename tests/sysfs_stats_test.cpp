#include "test_support.hpp"

#include <millena/sysfs_stats.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <stdexcept>

namespace
{
void write_file(const std::filesystem::path& path, const std::string& content)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream(path) << content;
}
}

TEST(SysfsStatsTest, SumsCountersAndBuildsGeneration)
{
    const millena::test::TempDir root;
    const auto interface = root.path() / "net" / "eth0";
    write_file(interface / "statistics" / "rx_bytes", "1000\n");
    write_file(interface / "statistics" / "tx_bytes", "234\n");
    write_file(interface / "ifindex", "3\n");
    write_file(root.path() / "boot_id", "abc\n");

    const millena::SysfsStats stats("eth0", root.path() / "net", root.path() / "boot_id");
    const auto sample = stats.sample();
    EXPECT_EQ(sample.bytes, 1234u);
    EXPECT_EQ(sample.generation, "abc/3");
}

TEST(SysfsStatsTest, FailsOnMissingOrInvalidCounters)
{
    const millena::test::TempDir root;
    const auto interface = root.path() / "net" / "eth0";
    write_file(root.path() / "boot_id", "abc\n");
    write_file(interface / "ifindex", "3\n");

    const millena::SysfsStats stats("eth0", root.path() / "net", root.path() / "boot_id");
    EXPECT_THROW(stats.sample(), std::runtime_error);

    write_file(interface / "statistics" / "rx_bytes", "12x\n");
    write_file(interface / "statistics" / "tx_bytes", "1\n");
    EXPECT_THROW(stats.sample(), std::runtime_error);
}
