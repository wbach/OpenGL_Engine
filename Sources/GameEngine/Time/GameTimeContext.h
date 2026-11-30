#pragma once
#include <Time/Time.h>

namespace GameEngine
{
struct GameTimeContext
{
    Core::Time::Delta deltaTime{0};
    Core::Time::Delta deltaTimeNoModified{0};

    float startTime{0.f};
    float fps{0.f};
};
}  // namespace GameEngine
