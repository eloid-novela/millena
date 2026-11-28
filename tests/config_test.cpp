#include "test_support.hpp"

#include <millena/config.hpp>

#include <gtest/gtest.h>

#include <fstream>
#include <stdexcept>

using millena::Config;
using millena::Period;

namespace
{
std::string config_json(
    const std::string& limit = "5",
    const std::string& period = "\"monthly\"",
    const std::string& interface = "\"eth0\"",
    const std::string& poll = "60")
{
    return R"({"limit_gb": )" + limit + R"(, "period": )" + period + R"(, "interface": )" + interface +
           R"(, "poll_interval_seconds": )" + poll + "}";
}
}

TEST(ConfigTest, ParsesValidConfiguration)
{
    const auto config = Config::parse(config_json());
    EXPECT_EQ(config.limit_bytes, 5'000'000'000u);
    EXPECT_EQ(config.period, Period::monthly);
    EXPECT_EQ(config.interface, "eth0");
    EXPECT_EQ(config.poll_interval_seconds, 60u);
    EXPECT_EQ(config.state_file, "/var/lib/millena/state.json");
}

TEST(ConfigTest, ParsesFractionalLimitExactly)
{
    EXPECT_EQ(Config::parse(config_json("0.02")).limit_bytes, 20'000'000u);
    EXPECT_EQ(Config::parse(config_json("1.5")).limit_bytes, 1'500'000'000u);
}

TEST(ConfigTest, ParsesAllPeriods)
{
    EXPECT_EQ(Config::parse(config_json("5", "\"daily\"")).period, Period::daily);
    EXPECT_EQ(Config::parse(config_json("5", "\"weekly\"")).period, Period::weekly);
}

TEST(ConfigTest, RejectsInvalidValues)
{
    EXPECT_THROW(Config::parse(config_json("0")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("-1")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("\"5\"")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("1e20")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"yearly\"")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"eth0\"", "1.2")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"eth0\"", "0")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"eth0\"", "-5")), std::runtime_error);
}

TEST(ConfigTest, RejectsBadInterfaceNames)
{
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"\"")), std::runtime_error);
    // 16 characters: would be truncated by the kernel and could match another interface.
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"abcdefghijklmnop\"")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"../lo\"")), std::runtime_error);
    EXPECT_THROW(Config::parse(config_json("5", "\"monthly\"", "\"..\"")), std::runtime_error);
    EXPECT_NO_THROW(Config::parse(config_json("5", "\"monthly\"", "\"abcdefghijklmno\"")));
}

TEST(ConfigTest, RejectsMissingFieldsAndMalformedJson)
{
    EXPECT_THROW(Config::parse(R"({"period": "daily", "interface": "lo", "poll_interval_seconds": 1})"),
                 std::runtime_error);
    EXPECT_THROW(Config::parse("{not json"), std::runtime_error);
    EXPECT_THROW(Config::parse("[]"), std::runtime_error);
}

TEST(ConfigTest, LoadResolvesRelativeStateFileAgainstConfigDirectory)
{
    const millena::test::TempDir directory;
    const auto path = directory.path() / "millena.json";
    {
        std::ofstream file(path);
        file << R"({"limit_gb": 1, "period": "daily", "interface": "lo",
                    "poll_interval_seconds": 10, "state_file": "state.json"})";
    }

    const auto config = Config::load(path);
    EXPECT_EQ(config.state_file, directory.path() / "state.json");
}

TEST(ConfigTest, LoadFailsForMissingFile)
{
    EXPECT_THROW(Config::load("/nonexistent/millena.json"), std::runtime_error);
}
