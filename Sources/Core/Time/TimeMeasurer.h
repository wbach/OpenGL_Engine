#pragma once
#include <chrono>
#include <cstdint>
#include <functional>
#include <vector>

#include "EngineApi.h"
#include "Time/Time.h"
#include "Types.h"

namespace Core::Time
{
class ENGINE_API CTimeMeasurer
{
public:
    using Clock     = std::chrono::steady_clock;
    using Timepoint = Clock::time_point;
    using Callback  = std::function<void()>;

    CTimeMeasurer();
    CTimeMeasurer(uint32 lockFps, uint32 frequency = 1000);
    ~CTimeMeasurer();

    Core::Time::Delta GetDeltaTime() const;
    void setLockFps(uint32 lockFps);

    int64 GetFps() const;

    void StartFrame();
    void EndFrame();

    void AddOnTickCallback(Callback c);
    void clearCallbacks();

private:
    Nanoseconds CalculateTime(const Timepoint&, const Timepoint&) const;
    void CalculateFpsAndCallIfTimeElapsed();
    void RunCallbacks() const;
    void Lock();

private:
    // timing
    Timepoint currentTime_{};
    Timepoint previousTime_{};
    Timepoint nextFrameTime_{};

    uint32 lockFps_{0};

    int64 frequency_{0};      // ns
    int64 frameTime_{0};      // ns
    int64 periodTime_{0};     // ns
    int64 lockframeTime_{0};  // ns
    Core::Time::Delta deltaTime_;

    std::chrono::nanoseconds frameDuration_{};

    int64 fps_{0};
    int64 frameCount_{0};

    std::vector<Callback> callbacks_;
};
}  // namespace Core::Time
