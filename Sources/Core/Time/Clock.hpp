#pragma once
#include <Types.h>

namespace Core::Time
{
class CClock
{
public:
    CClock(Delta timeInterval)
        : timeInterval(timeInterval)
        , currentTime(std::chrono::steady_clock::now())
        , prevTime(std::chrono::steady_clock::now())
    {
    }

    bool OnTick()
    {
        currentTime = std::chrono::steady_clock::now();

        auto delta = currentTime - prevTime;

        if (delta < timeInterval)
            return false;

        prevTime = currentTime;
        return true;
    }

private:
    Delta timeInterval;
    Timepoint time, currentTime, prevTime;
};
}  // namespace Core::Time
