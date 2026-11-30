#pragma once
#include <Time/Time.h>
#include <math.h>

#include <ostream>

namespace GameEngine
{
inline Core::Time::Delta CalculateTime(int hour, int minute, int second = 0)
{
    return std::chrono::duration_cast<Core::Time::Delta>(std::chrono::hours{hour} + std::chrono::minutes{minute} +
                                                         std::chrono::seconds{second});
}

class GameTime
{
public:
    GameTime();
    virtual ~GameTime() = default;

    virtual void Update(Core::Time::Delta);
    virtual void SetTime(Core::Time::Nanoseconds);

    Core::Time::Hours GetHours() const;
    Core::Time::Minutes GetMinutes() const;
    Core::Time::Seconds GetSeconds() const;
    Core::Time::Nanoseconds GetTime() const;
    Core::Time::Delta GetDeltaTime() const;
    Core::Time::Delta GetDeltaGameTime() const;
    Core::Time::HourMinuteSecond GetHourMinuteSecond() const;

    void SetHourMinuteSecond(const Core::Time::HourMinuteSecond&);
    void SetHour(Core::Time::Hours);
    void SetMinute(Core::Time::Minutes);
    void SetSecond(Core::Time::Seconds);
    void SetDayLengthInSeconds(Core::Time::Seconds);

    Core::Time::Seconds GetDayLengthInSeconds() const;

private:
    static Core::Time::Delta WrapTimeOfDay(Core::Time::Delta) noexcept;

protected:
    Core::Time::Nanoseconds currentTime_;
    Core::Time::Delta deltaTime_;
    Core::Time::Delta deltaGameTime_;

    Core::Time::Seconds realTimePerGameDay_;
};

std::ostream& hourminutes(std::ostream&);
std::ostream& operator<<(std::ostream&, const GameTime&);
std::ostream& operator<<(std::ostream&, const Core::Time::HourMinuteSecond&);
}  // namespace GameEngine
