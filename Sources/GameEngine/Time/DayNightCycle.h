#pragma once
#include <Types.h>

#include "GameTime.h"

namespace GameEngine
{
namespace Components
{
class DirectionalLightComponent;
}

class DayNightCycle : public GameTime
{
public:
    DayNightCycle();
    void Update(Core::Time::Delta) override;
    void SetTime(Core::Time::Nanoseconds) override;

    void UpdateSunLight();
    void UpdateSunColor();
    void UpdateSunPosition();
    void CalculateBlendFactor();
    void SetDirectionalLight(Components::DirectionalLightComponent*);

    bool IsDay() const;
    bool IsNight() const;
    bool IsMorning() const;
    bool IsEvening() const;
    bool IsFirstHalfMorning() const;
    bool IsFirstHalfEvening() const;
    float GetDayNightBlendFactor() const;

private:
    Components::DirectionalLightComponent* directionalLight;
    Color sunRiseColor;
    Color midDayColor;
    Color sunSetColor;
    Color nightColor;

    float dayNightBlendFactor;
    Core::Time::Nanoseconds dayStart;
    Core::Time::Nanoseconds dayEnd;
    Core::Time::Nanoseconds nightStart;
    Core::Time::Nanoseconds nightEnd;
    Core::Time::Nanoseconds morningDuration;
    Core::Time::Nanoseconds eveningDuration;

    vec3 defaultSunPos;
};

inline float DayNightCycle::GetDayNightBlendFactor() const
{
    return dayNightBlendFactor;
}

}  // namespace GameEngine
