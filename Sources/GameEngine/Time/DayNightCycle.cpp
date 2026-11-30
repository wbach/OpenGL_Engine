#include "DayNightCycle.h"

#include <Logger/Log.h>
#include <Types.h>

#include "GameEngine/Components/Lights/DirectionalLightComponent.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Time/GameTime.h"
#include "Math/GLM/GLMUtils.h"

namespace GameEngine
{
namespace
{
bool inRange(Core::Time::Nanoseconds t, Core::Time::Nanoseconds a, Core::Time::Nanoseconds b)
{
    if (a < b)
        return (t >= a && t <= b);
    return (t >= a || t <= b);  // wrap-around przez zero
}
}  // namespace

DayNightCycle::DayNightCycle()
    : GameTime()
    , directionalLight{nullptr}
    , sunRiseColor(vec3(1.000, 0.766, 0.545) * 2.f)
    , midDayColor(vec3(1.000, 0.937, 0.882) * 2.f)
    , sunSetColor(vec3(1.000, 0.720, 0.460) * 2.f)
    , nightColor(vec3(0.1, 0.1, 0.2f) * 2.f)
    , dayNightBlendFactor(0.5f)
    , dayStart(CalculateTime(7, 00))
    , dayEnd(CalculateTime(20, 00))
    , nightStart(CalculateTime(21, 00))
    , nightEnd(CalculateTime(6, 00))
{
    morningDuration = dayStart - nightEnd;
    eveningDuration = nightStart - dayEnd;
    defaultSunPos   = vec3(10000, 15000, 10000);

    CalculateBlendFactor();
}
void DayNightCycle::Update(Core::Time::Delta deltaTime)
{
    GameTime::Update(deltaTime);
    CalculateBlendFactor();
    UpdateSunLight();
}

void DayNightCycle::SetTime(Core::Time::Nanoseconds time)
{
    GameTime::SetTime(time);
    CalculateBlendFactor();
    UpdateSunLight();
}

void DayNightCycle::UpdateSunLight()
{
    if (directionalLight and directionalLight->isDayNightCycleControlled)
    {
        UpdateSunColor();
        UpdateSunPosition();
    }

    else if (directionalLight)
    {
        directionalLight = nullptr;
        LOG_DEBUG << "Directional light can not be controlled any more by day night cycle.";
    }
}

void DayNightCycle::UpdateSunColor()
{
    if (directionalLight == nullptr)
    {
        return;
    }

    if (IsNight())
    {
        directionalLight->color = nightColor;
    }
    if (IsDay())
    {
        directionalLight->color = midDayColor;
    }
    if (IsMorning())
    {
        Color color;
        auto half_moorning_duration = std::chrono::duration<float>{morningDuration}.count() / 2.f;
        if (IsFirstHalfMorning())
        {
            auto r = std::chrono::duration<float>{currentTime_ - nightEnd}.count() * 1.f / half_moorning_duration;
            color  = Utils::ColorLerpRGB(nightColor, sunRiseColor, r);
        }
        else
        {
            auto r = (std::chrono::duration<float>{currentTime_ - nightEnd}.count() - half_moorning_duration) * 1.f /
                     half_moorning_duration;
            color = Utils::ColorLerpRGB(sunRiseColor, midDayColor, r);
        }
        directionalLight->color = color;
    }
    if (IsEvening())
    {
        Color color;
        float half_evening = std::chrono::duration<float>{eveningDuration}.count() / 2.f;
        if (IsFirstHalfEvening())
        {
            auto r = std::chrono::duration<float>{currentTime_ - dayEnd}.count() * 1.f / half_evening;
            color  = Utils::ColorLerpRGB(midDayColor, sunSetColor, r);
        }
        else
        {
            auto r = (std::chrono::duration<float>{currentTime_ - dayEnd}.count() - half_evening) * 1.f / half_evening;
            color  = Utils::ColorLerpRGB(sunSetColor, nightColor, r);
        }
        directionalLight->color = color;
    }
}

void DayNightCycle::UpdateSunPosition()
{
    if (!directionalLight)
        return;

    const float ARC    = glm::radians(200.0f);        // 200 stopni łuk
    const float EXTRA  = ARC - glm::radians(180.0f);  // nadwyżka = 20°
    const float SHIFT  = -EXTRA * 0.5f;               // -10°
    const float radius = 15000.0f;

    glm::vec3 pos;
    float angle;

    const bool night            = inRange(currentTime_, nightStart, nightEnd);
    constexpr auto DAY_DURATION = std::chrono::duration_cast<Core::Time::Delta>(std::chrono::hours{24});

    if (not night)
    {
        auto dayLength = nightStart - nightEnd;

        if (dayLength <= Core::Time::Delta::zero())
            dayLength += DAY_DURATION;

        auto elapsed = currentTime_ - nightEnd;

        if (elapsed < Core::Time::Delta::zero())
            elapsed += DAY_DURATION;

        const float dayProgress = Core::Time::Progress(elapsed, dayLength);

        // SUN: angle from -10° to 190°
        angle = SHIFT + ARC * dayProgress;

        pos.x = radius * cos(angle);
        pos.z = radius * sin(angle);
        pos.y = radius * sin(angle);

        directionalLight->GetParentGameObject().SetWorldPosition(pos);
    }
    else
    {
        auto nightLength = nightEnd - nightStart;
        if (nightLength <= Core::Time::Delta::zero())
            nightLength += DAY_DURATION;

        auto elapsed = currentTime_ - nightStart;
        if (elapsed < Core::Time::Delta::zero())
            elapsed += DAY_DURATION;

        const float nightProgress = Core::Time::Progress(elapsed, nightLength);

        // MOON: reverse angle from 190° to -10°
        angle = SHIFT + ARC * (1.0f - nightProgress);

        pos.x = radius * cos(angle);
        pos.z = radius * sin(angle);
        pos.y = radius * sin(angle);

        directionalLight->GetParentGameObject().SetWorldPosition(pos);
    }
}

void DayNightCycle::CalculateBlendFactor()
{
    if (IsMorning())
    {
        dayNightBlendFactor = (currentTime_ - nightEnd) / morningDuration;
    }
    else if (IsEvening())
    {
        dayNightBlendFactor = 1.f - (currentTime_ - dayEnd) / eveningDuration;
    }
    else if (IsDay())
    {
        dayNightBlendFactor = 1.f;
    }
    else if (IsNight())
    {
        dayNightBlendFactor = 0.f;
    }
}

void DayNightCycle::SetDirectionalLight(Components::DirectionalLightComponent* light)
{
    if (not light->isDayNightCycleControlled)
    {
        LOG_DEBUG << "Light can not be controlled by day night cycle.";
        return;
    }

    defaultSunPos    = light->GetParentGameObject().GetWorldTransform().GetPosition();
    directionalLight = light;
    UpdateSunLight();
}

bool DayNightCycle::IsDay() const
{
    return (currentTime_ > dayStart && currentTime_ <= dayEnd);
}

bool DayNightCycle::IsNight() const
{
    return (currentTime_ > nightStart || currentTime_ <= nightEnd);
}

bool DayNightCycle::IsMorning() const
{
    return (currentTime_ > nightEnd && currentTime_ <= dayStart);
}

bool DayNightCycle::IsEvening() const
{
    return (currentTime_ > dayEnd && currentTime_ <= nightStart);
}

bool DayNightCycle::IsFirstHalfMorning() const
{
    return (currentTime_ > nightEnd && currentTime_ < (nightEnd + morningDuration / 2.f));
}

bool DayNightCycle::IsFirstHalfEvening() const
{
    return (currentTime_ > dayEnd && currentTime_ < (dayEnd + eveningDuration / 2.f));
}
}  // namespace GameEngine
