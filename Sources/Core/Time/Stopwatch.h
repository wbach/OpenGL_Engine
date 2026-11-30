#pragma once
#include <Types.h>

#include <chrono>
#include <functional>

namespace Core::Time
{
class ENGINE_API Stopwatch
{
public:
    Stopwatch();

    uint64 GetTimeMilliseconds() const;
    uint64 GetTimeMicroseconds() const;
    uint64 GetTimeNanoseconds() const;
    std::string FormatElapsed() const;

    void Reset();

private:
    Timepoint start_;
};
}  // namespace Core::Time
