#pragma once

#include <Time/ITimerService.h>
#include <gmock/gmock.h>

namespace Core::Time
{
class TimerServiceMock : public ITimerService
{
public:
    MOCK_METHOD(IdType, timer, (const std::chrono::milliseconds&, std::function<void()>), (override));
    MOCK_METHOD(IdType, periodicTimer, (const std::chrono::milliseconds&, std::function<void()>), (override));
    MOCK_METHOD(void, cancel, (IdType), (override));
    MOCK_METHOD(void, finish, (IdType), (override));
};
}  // namespace Core::Time
