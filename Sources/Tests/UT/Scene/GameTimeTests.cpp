
#include <GameEngine/Time/GameTime.h>
#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace GameEngine::Tests
{
namespace
{
using namespace std::chrono_literals;

using Delta       = Core::Time::Delta;
using Nanoseconds = Core::Time::Nanoseconds;

template <typename Rep, typename Period>
Delta ToDelta(std::chrono::duration<Rep, Period> duration)
{
    return std::chrono::duration_cast<Delta>(duration);
}

}  // namespace

class GameTimeTest : public ::testing::Test
{
protected:
    GameTime gameTime_;
};

// ------------------------------------------------------------
// Initial state
// ------------------------------------------------------------

TEST_F(GameTimeTest, StartsAtNoon)
{
    EXPECT_EQ(gameTime_.GetTime().count(), ToDelta(12h).count());

    EXPECT_EQ(gameTime_.GetHours().count(), 12);
    EXPECT_EQ(gameTime_.GetMinutes().count(), 720);
    EXPECT_EQ(gameTime_.GetSeconds().count(), 43200);

    EXPECT_EQ(gameTime_.GetDeltaTime().count(), 0);
    EXPECT_EQ(gameTime_.GetDeltaGameTime().count(), 0);

    EXPECT_EQ(gameTime_.GetDayLengthInSeconds().count(), 7200);
}

// ------------------------------------------------------------
// SetTime
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetTimeSetsTimeOfDay)
{
    const auto expected = ToDelta(8h + 30min + 15s);

    gameTime_.SetTime(expected);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetTimeWrapsAfter24Hours)
{
    gameTime_.SetTime(ToDelta(25h + 30min + 15s));

    const auto expected = ToDelta(1h + 30min + 15s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetTimeWrapsNegativeTime)
{
    gameTime_.SetTime(ToDelta(-1s));

    const auto expected = ToDelta(24h - 1s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetTimeWrapsExactlyAtMidnight)
{
    gameTime_.SetTime(ToDelta(24h));

    EXPECT_EQ(gameTime_.GetTime().count(), 0);
}

// ------------------------------------------------------------
// Update
// ------------------------------------------------------------

TEST_F(GameTimeTest, UpdateAdvancesGameTime)
{
    // One in-game day takes two real-world hours.
    // Therefore, game time advances 12 times faster.
    gameTime_.Update(ToDelta(1s));

    EXPECT_EQ(gameTime_.GetDeltaTime().count(), ToDelta(1s).count());
    EXPECT_EQ(gameTime_.GetDeltaGameTime().count(), ToDelta(12s).count());

    const auto expected = ToDelta(12h + 12s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, UpdateRespectsConfiguredDayLength)
{
    // One real-world day equals one in-game day.
    gameTime_.SetDayLengthInSeconds(Core::Time::Seconds{86400});

    const auto dt = ToDelta(250ms);

    gameTime_.Update(dt);

    EXPECT_EQ(gameTime_.GetDeltaTime().count(), dt.count());
    EXPECT_EQ(gameTime_.GetDeltaGameTime().count(), dt.count());

    EXPECT_EQ(gameTime_.GetTime().count(), (ToDelta(12h) + dt).count());
}

TEST_F(GameTimeTest, UpdatePreservesNanosecondPrecision)
{
    gameTime_.SetDayLengthInSeconds(Core::Time::Seconds{86400});

    const auto dt = Nanoseconds{16'666'667};

    gameTime_.Update(dt);

    EXPECT_EQ(gameTime_.GetDeltaGameTime().count(), dt.count());
    EXPECT_EQ(gameTime_.GetTime().count(), (ToDelta(12h) + dt).count());
}

TEST_F(GameTimeTest, UpdateWrapsAtMidnight)
{
    gameTime_.SetTime(ToDelta(23h + 59min + 59s));

    gameTime_.Update(ToDelta(1s));

    // Default game speed is 12x.
    // 23:59:59 + 12 seconds = 00:00:11.
    const auto expected = ToDelta(11s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, UpdateWithZeroDeltaDoesNotChangeTime)
{
    const auto initialTime = gameTime_.GetTime();

    gameTime_.Update(Delta::zero());

    EXPECT_EQ(gameTime_.GetTime().count(), initialTime.count());
    EXPECT_EQ(gameTime_.GetDeltaTime().count(), 0);
    EXPECT_EQ(gameTime_.GetDeltaGameTime().count(), 0);
}

// ------------------------------------------------------------
// SetHourMinuteSecond
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetHourMinuteSecondSetsTime)
{
    const auto hms = Core::Time::MakeTime(8, 30, 45);

    gameTime_.SetHourMinuteSecond(hms);

    const auto expected = ToDelta(8h + 30min + 45s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetHourMinuteSecondPreservesSubseconds)
{
    constexpr Nanoseconds subseconds{123'456'789};

    const auto hms = Core::Time::MakeTime(8, 30, 45, subseconds);

    gameTime_.SetHourMinuteSecond(hms);

    const auto expected = ToDelta(8h + 30min + 45s + subseconds);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

// ------------------------------------------------------------
// SetHour
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetHourChangesOnlyHour)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s + 123ns));

    gameTime_.SetHour(Core::Time::Hours{10});

    const auto expected = ToDelta(10h + 15min + 42s + 123ns);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetHourWrapsAfter24Hours)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s));

    gameTime_.SetHour(Core::Time::Hours{25});

    const auto expected = ToDelta(1h + 15min + 42s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

// ------------------------------------------------------------
// SetMinute
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetMinuteChangesOnlyMinute)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s + 123ns));

    gameTime_.SetMinute(Core::Time::Minutes{30});

    const auto expected = ToDelta(8h + 30min + 42s + 123ns);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetMinuteAllowsOverflow)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s));

    gameTime_.SetMinute(Core::Time::Minutes{70});

    const auto expected = ToDelta(9h + 10min + 42s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

// ------------------------------------------------------------
// SetSecond
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetSecondChangesOnlySecond)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s + 123ns));

    gameTime_.SetSecond(Core::Time::Seconds{5});

    const auto expected = ToDelta(8h + 15min + 5s + 123ns);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

TEST_F(GameTimeTest, SetSecondAllowsOverflow)
{
    gameTime_.SetTime(ToDelta(8h + 15min + 42s));

    gameTime_.SetSecond(Core::Time::Seconds{90});

    const auto expected = ToDelta(8h + 16min + 30s);

    EXPECT_EQ(gameTime_.GetTime().count(), expected.count());
}

// ------------------------------------------------------------
// Getters
// ------------------------------------------------------------

TEST_F(GameTimeTest, GetHoursMinutesAndSecondsReturnElapsedTime)
{
    gameTime_.SetTime(ToDelta(13h + 27min + 45s + 999ns));

    EXPECT_EQ(gameTime_.GetHours().count(), 13);
    EXPECT_EQ(gameTime_.GetMinutes().count(), 807);
    EXPECT_EQ(gameTime_.GetSeconds().count(), 48465);
}

TEST_F(GameTimeTest, GetHourMinuteSecondReturnsCorrectComponents)
{
    gameTime_.SetTime(ToDelta(13h + 27min + 45s + 999ns));

    const auto hms = gameTime_.GetHourMinuteSecond();

    EXPECT_EQ(hms.hours().count(), 13);
    EXPECT_EQ(hms.minutes().count(), 27);
    EXPECT_EQ(hms.seconds().count(), 45);
    EXPECT_EQ(hms.subseconds().count(), 999);
}

// ------------------------------------------------------------
// SetDayLengthInSeconds
// ------------------------------------------------------------

TEST_F(GameTimeTest, SetDayLengthChangesDayLength)
{
    gameTime_.SetDayLengthInSeconds(Core::Time::Seconds{3600});

    EXPECT_EQ(gameTime_.GetDayLengthInSeconds().count(), 3600);
}

TEST_F(GameTimeTest, SetDayLengthRejectsZero)
{
    EXPECT_THROW(gameTime_.SetDayLengthInSeconds(Core::Time::Seconds{0}), std::invalid_argument);
}

TEST_F(GameTimeTest, SetDayLengthRejectsNegativeValue)
{
    EXPECT_THROW(gameTime_.SetDayLengthInSeconds(Core::Time::Seconds{-1}), std::invalid_argument);
}

// ------------------------------------------------------------
// Stream operators
// ------------------------------------------------------------

TEST_F(GameTimeTest, StreamOutputsGameTime)
{
    gameTime_.SetTime(ToDelta(7h + 5min + 9s));

    std::ostringstream stream;
    stream << gameTime_;

    EXPECT_EQ(stream.str(), "Current time: 07:05:09");
}

TEST_F(GameTimeTest, HourMinuteSecondStreamOutputsTime)
{
    const auto hms = Core::Time::MakeTime(7, 5, 9);

    std::ostringstream stream;
    stream << hms;

    EXPECT_EQ(stream.str(), "07:05:09");
}

TEST_F(GameTimeTest, HourMinutesManipulatorOmitsSeconds)
{
    gameTime_.SetTime(ToDelta(7h + 5min + 9s));

    std::ostringstream stream;
    stream << hourminutes << gameTime_;

    EXPECT_EQ(stream.str(), "Current time: 07:05");
}

}  // namespace GameEngine::Tests
