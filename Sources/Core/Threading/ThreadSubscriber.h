#pragma once
#include <Types.h>

#include <atomic>
#include <functional>

#include "Diagnostics/MeasurementHandler.h"
#include "Threading/Thread.hpp"
#include "Time/TimeMeasurer.h"

namespace Utils
{
namespace Thread
{
typedef std::function<void(const Core::Time::DeltaTime&)> FrameFunc;

class ThreadSubscriber
{
public:
    ThreadSubscriber(const std::string& label, FrameFunc func, MeasurementHandler&, uint32);
    ThreadSubscriber(const ThreadSubscriber& s) = delete;
    ~ThreadSubscriber();

    void Start();
    void Stop();
    void Update();
    void PrintFps();
    bool IsStarted() const;
    void SetFpsLimit(uint32);
    void setTimeMultiplayer(float);

private:
    MeasurementValue& measurementValue_;
    FrameFunc func;
    std::thread thread;
    std::atomic_bool isRunning;
    Core::Time::CTimeMeasurer timeMeasurer;
    std::string label_;
    float timeMultiplayer_;
};
}  // namespace Thread
}  // namespace Utils
