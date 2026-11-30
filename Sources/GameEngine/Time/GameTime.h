#pragma once
#include <Time/Time.h>
#include <math.h>

#include <ostream>

namespace GameEngine
{
inline float CalculateTime(int hour, int minute)
{
    return (hour + minute / 60.0f) / 24.0f;
}

class GameTime
{
public:
    struct HourMinuteSecond
    {
        int hour{0};
        int minute{0};
        int second{0};
    };

    GameTime();
    virtual ~GameTime() = default;

    virtual void Update(Core::Time::Delta);
    virtual void SetTime(float);

    float GetHours() const;
    float GetMinutes() const;
    float GetSeconds() const;
    float GetTime() const;
    Core::Time::Delta GetDeltaTime() const;
    Core::Time::Delta GetDeltaGameTime() const;
    HourMinuteSecond GetHourMinuteSecond() const;

    void SetHourMinuteSecond(const HourMinuteSecond& hms);
    void SetHour(float hours);
    void SetMinute(float minutes);
    void SetSecond(float seconds);
    void SetDayLengthInSeconds(float seconds);

private:
    float WrapNormalized(float);

protected:
    float currentTime_;
    Core::Time::Delta deltaTime_;
    Core::Time::Delta deltaGameTime_;
    float dayLengthSeconds_;
};

std::ostream& hourminutes(std::ostream&);
std::ostream& operator<<(std::ostream&, const GameTime&);
std::ostream& operator<<(std::ostream&, const GameTime::HourMinuteSecond&);
}  // namespace GameEngine
