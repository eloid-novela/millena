#include "test_support.hpp"

#include <millena/limiter.hpp>
#include <millena/usage_state.hpp>

#include <gtest/gtest.h>

#include <fstream>

using millena::Config;
using millena::Limiter;
using millena::Period;
using millena::Sample;
using millena::StateStore;
using millena::test::utc;

namespace
{
class FakeStats : public millena::StatsSource
{
public:
    Sample sample() const override
    {
        return current;
    }

    Sample current{.bytes = 0, .generation = "boot-a/2"};
};

class LimiterTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        millena::test::use_utc();
    }

    Config config{
        .limit_bytes = 1'000,
        .period = Period::daily,
        .interface = "eth0",
        .poll_interval_seconds = 60,
        .state_file = {},
    };
    millena::test::TempDir directory;
    StateStore store{directory.path() / "state.json"};
    FakeStats stats;

    const std::int64_t day1 = utc(2026, 11, 28, 10);
};
}

TEST_F(LimiterTest, FirstRunStartsCountingFromCurrentCounter)
{
    stats.current.bytes = 5'000'000;
    Limiter limiter(config, stats, store);

    const auto status = limiter.update(day1);
    EXPECT_EQ(status.used_bytes, 0u);
    EXPECT_FALSE(status.limit_reached);
    EXPECT_EQ(status.period_start, utc(2026, 11, 28));
}

TEST_F(LimiterTest, AccumulatesDeltasAndReachesLimit)
{
    Limiter limiter(config, stats, store);
    limiter.update(day1);

    stats.current.bytes = 600;
    EXPECT_EQ(limiter.update(day1 + 60).used_bytes, 600u);

    stats.current.bytes = 1'000;
    const auto status = limiter.update(day1 + 120);
    EXPECT_EQ(status.used_bytes, 1'000u);
    EXPECT_TRUE(status.limit_reached);
}

TEST_F(LimiterTest, CounterDropCountsAsRestart)
{
    stats.current.bytes = 900;
    Limiter limiter(config, stats, store);
    limiter.update(day1);

    // Counter went backwards (e.g. driver reset): count everything since zero.
    stats.current.bytes = 300;
    EXPECT_EQ(limiter.update(day1 + 60).used_bytes, 300u);
}

TEST_F(LimiterTest, RebootDoesNotResetUsage)
{
    {
        Limiter limiter(config, stats, store);
        limiter.update(day1);
        stats.current.bytes = 700;
        limiter.update(day1 + 60);
    }

    // After a reboot the counter restarts and may already exceed the old value.
    stats.current = Sample{.bytes = 800, .generation = "boot-b/2"};
    Limiter limiter(config, stats, store);
    const auto status = limiter.update(day1 + 3600);
    EXPECT_EQ(status.used_bytes, 1'500u);
    EXPECT_TRUE(status.limit_reached);
}

TEST_F(LimiterTest, NewPeriodResetsUsage)
{
    Limiter limiter(config, stats, store);
    limiter.update(day1);
    stats.current.bytes = 1'200;
    EXPECT_TRUE(limiter.update(day1 + 60).limit_reached);

    stats.current.bytes = 1'300;
    const auto next_day = limiter.update(utc(2026, 11, 29, 0, 0, 30));
    EXPECT_TRUE(next_day.new_period);
    EXPECT_EQ(next_day.used_bytes, 0u);
    EXPECT_FALSE(next_day.limit_reached);
    EXPECT_EQ(next_day.period_start, utc(2026, 11, 29));

    stats.current.bytes = 1'400;
    EXPECT_EQ(limiter.update(utc(2026, 11, 29, 0, 1, 30)).used_bytes, 100u);
}

TEST_F(LimiterTest, ClockGoingBackwardsKeepsUsage)
{
    Limiter limiter(config, stats, store);
    limiter.update(day1);
    stats.current.bytes = 500;
    limiter.update(day1 + 60);

    stats.current.bytes = 600;
    const auto status = limiter.update(utc(2026, 11, 27, 10));
    EXPECT_FALSE(status.new_period);
    EXPECT_EQ(status.used_bytes, 600u);
}

TEST_F(LimiterTest, PersistsDisabledFlag)
{
    {
        Limiter limiter(config, stats, store);
        EXPECT_FALSE(limiter.disabled_by_millena());
        limiter.update(day1);
        limiter.set_disabled_by_millena(true);
    }
    const Limiter limiter(config, stats, store);
    EXPECT_TRUE(limiter.disabled_by_millena());
}

TEST(StateStoreTest, RoundTripsAndRejectsCorruptedFiles)
{
    const millena::test::TempDir directory;
    const StateStore store(directory.path() / "nested" / "state.json");
    EXPECT_FALSE(store.load().has_value());

    store.save(millena::UsageState{
        .period_start = 42,
        .used_bytes = 7,
        .last_counter = 9,
        .generation = "g",
        .disabled_by_millena = true,
    });
    const auto loaded = store.load();
    ASSERT_TRUE(loaded.has_value());
    EXPECT_EQ(loaded->period_start, 42);
    EXPECT_EQ(loaded->used_bytes, 7u);
    EXPECT_EQ(loaded->last_counter, 9u);
    EXPECT_EQ(loaded->generation, "g");
    EXPECT_TRUE(loaded->disabled_by_millena);

    std::ofstream(directory.path() / "nested" / "state.json") << "{broken";
    EXPECT_THROW(store.load(), std::runtime_error);
}
