#include "GameTime.h"

#include <Logger/Log.h>

namespace GameEngine
{
namespace
{
constexpr auto GAME_DAY_DURATION = std::chrono::duration_cast<Core::Time::Delta>(std::chrono::hours{24});

int hourminutes_index()
{
    static const int index = std::ios_base::xalloc();
    return index;
}
}  // namespace

GameTime::GameTime()
    : currentTime_(std::chrono::duration_cast<Core::Time::Delta>(std::chrono::hours{12}))
    , deltaTime_(Core::Time::Delta::zero())
    , deltaGameTime_(Core::Time::Delta::zero())
    , realTimePerGameDay_(Core::Time::Seconds{7200})
{
}

void GameTime::Update(Core::Time::Delta dt)
{
    deltaTime_ = dt;

    if (realTimePerGameDay_ <= Core::Time::Seconds::zero())
    {
        deltaGameTime_ = Core::Time::Delta::zero();
        return;
    }

    const double gameSpeed =
        std::chrono::duration<double>{GAME_DAY_DURATION}.count() / std::chrono::duration<double>{realTimePerGameDay_}.count();

    deltaGameTime_ = std::chrono::round<Core::Time::Delta>(dt * gameSpeed);

    currentTime_ = WrapTimeOfDay(currentTime_ + deltaGameTime_);
}
void GameTime::SetTime(Core::Time::Nanoseconds time)
{
    currentTime_ = WrapTimeOfDay(time);
}
Core::Time::Hours GameTime::GetHours() const
{
    return std::chrono::duration_cast<Core::Time::Hours>(currentTime_);
}
Core::Time::Minutes GameTime::GetMinutes() const
{
    return std::chrono::duration_cast<Core::Time::Minutes>(currentTime_);
}
Core::Time::Seconds GameTime::GetSeconds() const
{
    return std::chrono::duration_cast<Core::Time::Seconds>(currentTime_);
}
Core::Time::Nanoseconds GameTime::GetTime() const
{
    return currentTime_;
}
Core::Time::Delta GameTime::GetDeltaTime() const
{
    return deltaTime_;
}
Core::Time::Delta GameTime::GetDeltaGameTime() const
{
    return deltaGameTime_;
}
Core::Time::HourMinuteSecond GameTime::GetHourMinuteSecond() const
{
    return Core::Time::HourMinuteSecond{currentTime_};
}
void GameTime::SetHourMinuteSecond(const Core::Time::HourMinuteSecond& hms)
{
    currentTime_ = WrapTimeOfDay(std::chrono::duration_cast<Core::Time::Delta>(hms.to_duration()));
}
void GameTime::SetHour(Core::Time::Hours hours)
{
    const auto hms  = GetHourMinuteSecond();
    const auto time = hours + hms.minutes() + hms.seconds() + hms.subseconds();
    currentTime_    = WrapTimeOfDay(std::chrono::duration_cast<Core::Time::Delta>(time));
}
void GameTime::SetMinute(Core::Time::Minutes minutes)
{
    const auto hms  = GetHourMinuteSecond();
    const auto time = hms.hours() + minutes + hms.seconds() + hms.subseconds();
    currentTime_    = WrapTimeOfDay(std::chrono::duration_cast<Core::Time::Delta>(time));
}
void GameTime::SetSecond(Core::Time::Seconds seconds)
{
    const auto hms  = GetHourMinuteSecond();
    const auto time = hms.hours() + hms.minutes() + seconds + hms.subseconds();
    currentTime_    = WrapTimeOfDay(std::chrono::duration_cast<Core::Time::Delta>(time));
}
void GameTime::SetDayLengthInSeconds(Core::Time::Seconds seconds)
{
    if (seconds <= Core::Time::Seconds::zero())
    {
        throw std::invalid_argument("Game day length must be greater than zero.");
    }

    realTimePerGameDay_ = seconds;
}
Core::Time::Seconds GameTime::GetDayLengthInSeconds() const
{
    return realTimePerGameDay_;
}
Core::Time::Delta GameTime::WrapTimeOfDay(Core::Time::Delta time) noexcept
{
    const auto dayTicks = GAME_DAY_DURATION.count();
    auto ticks          = time.count() % dayTicks;
    if (ticks < 0)
    {
        ticks += dayTicks;
    }
    return Core::Time::Delta{ticks};
}
std::ostream& operator<<(std::ostream& os, const GameTime& gameTime)
{
    const auto& hms = gameTime.GetHourMinuteSecond();
    os << "Current time: " << hms;
    return os;
}
std::ostream& hourminutes(std::ostream& os)
{
    os.iword(hourminutes_index()) = 1;
    return os;
}
std::ostream& operator<<(std::ostream& os, const Core::Time::HourMinuteSecond& hms)
{
    const bool shortFormat        = os.iword(hourminutes_index()) == 1;
    os.iword(hourminutes_index()) = 0;

    os << std::setfill('0') << std::setw(2) << hms.hours().count() << ":" << std::setw(2) << hms.minutes().count();

    if (!shortFormat)
    {
        os << ":" << std::setw(2) << hms.seconds().count();
    }

    return os;
}
}  // namespace GameEngine
