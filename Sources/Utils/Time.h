#pragma once
#include <chrono>
#include <concepts>
#include <cstdint>

namespace Time
{
    using Nanoseconds  = std::chrono::nanoseconds;
    using Microseconds = std::chrono::microseconds;
    using Milliseconds = std::chrono::milliseconds;
    using Seconds      = std::chrono::seconds;

    constexpr Nanoseconds Ns(std::integral auto value) noexcept
    {
        return Nanoseconds{static_cast<Nanoseconds::rep>(value)};
    }

    constexpr Nanoseconds Us(std::integral auto value) noexcept
    {
        return std::chrono::duration_cast<Nanoseconds>(Microseconds{static_cast<Microseconds::rep>(value)});
    }

    constexpr Nanoseconds Ms(std::integral auto value) noexcept
    {
        return std::chrono::duration_cast<Nanoseconds>(Milliseconds{static_cast<Milliseconds::rep>(value)});
    }

    constexpr Nanoseconds Sec(std::integral auto value) noexcept
    {
        return std::chrono::duration_cast<Nanoseconds>(Seconds{static_cast<Seconds::rep>(value)});
    }

    inline Nanoseconds Ms(std::floating_point auto value) noexcept
    {
        return std::chrono::round<Nanoseconds>(std::chrono::duration<double, std::milli>{static_cast<double>(value)});
    }

    inline Nanoseconds Sec(std::floating_point auto value) noexcept
    {
        return std::chrono::round<Nanoseconds>(std::chrono::duration<double>{static_cast<double>(value)});
    }
}
