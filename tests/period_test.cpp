#include "test_support.hpp"

#include <millena/period.hpp>

#include <gtest/gtest.h>

using millena::Period;
using millena::period_start;
using millena::test::utc;

class PeriodTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        millena::test::use_utc();
    }
};

TEST_F(PeriodTest, DailyStartsAtMidnight)
{
    EXPECT_EQ(period_start(Period::daily, utc(2026, 11, 28, 15, 30)), utc(2026, 11, 28));
    EXPECT_EQ(period_start(Period::daily, utc(2026, 11, 28)), utc(2026, 11, 28));
}

TEST_F(PeriodTest, WeeklyStartsOnMonday)
{
    // 2026-11-23 is a Monday.
    EXPECT_EQ(period_start(Period::weekly, utc(2026, 11, 23, 9)), utc(2026, 11, 23));
    EXPECT_EQ(period_start(Period::weekly, utc(2026, 11, 28, 15)), utc(2026, 11, 23));
    EXPECT_EQ(period_start(Period::weekly, utc(2026, 11, 29, 23, 59, 59)), utc(2026, 11, 23));
    // Crosses a month boundary: Wednesday 2026-12-02 belongs to the week of Monday 2026-11-30.
    EXPECT_EQ(period_start(Period::weekly, utc(2026, 12, 2)), utc(2026, 11, 30));
}

TEST_F(PeriodTest, MonthlyStartsOnTheFirst)
{
    EXPECT_EQ(period_start(Period::monthly, utc(2026, 11, 28, 15)), utc(2026, 11, 1));
    EXPECT_EQ(period_start(Period::monthly, utc(2026, 12, 31, 23, 59, 59)), utc(2026, 12, 1));
}
