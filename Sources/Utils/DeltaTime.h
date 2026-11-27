#pragma once
#include <chrono>
#include <cmath>
#include <cstdint>
#include "Time.h"

class DeltaTime
{
public:
    using Nanoseconds = Time::Nanoseconds;
    static constexpr double NANOSECONDS_PER_SECOND = 1'000'000'000.0;

    constexpr DeltaTime() = default;
    constexpr explicit DeltaTime(Nanoseconds ns) noexcept
        : nanoseconds_{ns}
        , secondsDouble_{static_cast<double>(ns.count()) / NANOSECONDS_PER_SECOND}
        , secondsFloat_{static_cast<float>(secondsDouble_)}
    {
    }

    static constexpr DeltaTime FromNanoseconds(Nanoseconds ns) noexcept
    {
        return DeltaTime{ns};
    }

    static DeltaTime FromMilliseconds(double ms) noexcept
    {
        return DeltaTime{Time::Ms(ms)};
    }

    static DeltaTime FromSeconds(double seconds) noexcept
    {
        return DeltaTime{Time::Sec(seconds)};
    }

    constexpr DeltaTime(const DeltaTime&) noexcept            = default;
    constexpr DeltaTime& operator=(const DeltaTime&) noexcept = default;
    constexpr DeltaTime(DeltaTime&&) noexcept                 = default;
    constexpr DeltaTime& operator=(DeltaTime&&) noexcept      = default;

    DeltaTime operator*(float multiplier) const noexcept
    {
        return *this * static_cast<double>(multiplier);
    }

    DeltaTime operator*(double multiplier) const noexcept
    {
        const double scaled = static_cast<double>(nanoseconds_.count()) * multiplier;
        const auto ns       = static_cast<Nanoseconds::rep>(std::llround(scaled));
        return DeltaTime{Time::Ns(ns)};
    }

    friend DeltaTime operator*(float multiplier, const DeltaTime& dt) noexcept
    {
        return dt * multiplier;
    }

    friend DeltaTime operator*(double multiplier, const DeltaTime& dt) noexcept
    {
        return dt * multiplier;
    }

    constexpr Nanoseconds GetNanoseconds() const noexcept
    {
        return nanoseconds_;
    }
    constexpr double GetSeconds() const noexcept
    {
        return secondsDouble_;
    }
    constexpr float GetSecondsFloat() const noexcept
    {
        return secondsFloat_;
    }

private:
    Nanoseconds nanoseconds_{0};
    double secondsDouble_{0.0};
    float secondsFloat_{0.f};
};
