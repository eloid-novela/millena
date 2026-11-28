#include <millena/cli.hpp>

#include <gtest/gtest.h>

#include <vector>

using millena::parse_arguments;
using millena::UsageError;

namespace
{
millena::Options parse(std::vector<const char*> arguments)
{
    arguments.insert(arguments.begin(), "millena");
    return parse_arguments(static_cast<int>(arguments.size()), arguments.data());
}
}

TEST(CliTest, Defaults)
{
    const auto options = parse({});
    EXPECT_FALSE(options.config_path.empty());
    EXPECT_FALSE(options.once);
    EXPECT_FALSE(options.show_help);
}

TEST(CliTest, ParsesOptions)
{
    const auto options = parse({"--config", "a.json", "--once"});
    EXPECT_EQ(options.config_path, "a.json");
    EXPECT_TRUE(options.once);

    EXPECT_EQ(parse({"--config=b.json"}).config_path, "b.json");
    EXPECT_EQ(parse({"-c", "c.json"}).config_path, "c.json");
    EXPECT_TRUE(parse({"--help"}).show_help);
    EXPECT_TRUE(parse({"--version"}).show_version);
}

TEST(CliTest, RejectsBadArguments)
{
    EXPECT_THROW(parse({"--config"}), UsageError);
    EXPECT_THROW(parse({"--config="}), UsageError);
    EXPECT_THROW(parse({"--bogus"}), UsageError);
}
