#pragma once
#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <iomanip>
#include <ostream>

namespace Core::Time
{
using Nanoseconds  = std::chrono::nanoseconds;
using Microseconds = std::chrono::microseconds;
using Milliseconds = std::chrono::milliseconds;
using Seconds      = std::chrono::seconds;
using Minutes      = std::chrono::minutes;
using Hours        = std::chrono::hours;

struct HourMinuteSecond : std::chrono::hh_mm_ss<Nanoseconds>
{
    using Base = std::chrono::hh_mm_ss<Nanoseconds>;
    using Base::Base;

    constexpr HourMinuteSecond(const Base& value) noexcept
        : Base(value)
    {
    }
};

using Clock    = std::chrono::steady_clock;
using Point    = std::chrono::steady_clock::time_point;
using Delta    = Nanoseconds;
using Duration = Nanoseconds;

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

inline float Progress(Nanoseconds current, Nanoseconds total)
{
    if (total <= Nanoseconds::zero())
        return 0.f;

    const double progress = std::chrono::duration<double>{current}.count() / std::chrono::duration<double>{total}.count();
    return std::clamp(static_cast<float>(progress), 0.f, 1.f);
}

constexpr float Sec(Nanoseconds value) noexcept
{
    return std::chrono::duration<float>{value}.count();
}

inline Nanoseconds Scale(Nanoseconds value, double multiplier) noexcept
{
    return std::chrono::round<Nanoseconds>(value * static_cast<double>(multiplier));
}

constexpr HourMinuteSecond MakeTime(int h, int m = 0, int s = 0, Nanoseconds ns = Nanoseconds::zero())
{
    using namespace std::chrono;
    return HourMinuteSecond{hours{h} + minutes{m} + seconds{s} + nanoseconds{ns}};
}

inline int hourminutesIndex()
{
    static const int index = std::ios_base::xalloc();
    return index;
}

inline std::ostream& hourminutes(std::ostream& os)
{
    os.iword(hourminutesIndex()) = 1;
    return os;
}

inline std::ostream& operator<<(std::ostream& os, const HourMinuteSecond& hms)
{
    os << std::setfill('0') << std::setw(2) << hms.hours().count() << ":" << std::setw(2) << hms.minutes().count();

    if (os.iword(hourminutesIndex()) == 0)
    {
        os << ":" << std::setw(2) << hms.seconds().count();
    }

    os.iword(hourminutesIndex()) = 0;
    return os;
}
}  // namespace Core::Time
