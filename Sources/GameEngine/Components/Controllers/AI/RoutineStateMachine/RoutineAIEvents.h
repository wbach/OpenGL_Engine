#pragma once
#include <Types.h>

#include <variant>

namespace GameEngine
{
namespace Components
{
struct WorkStarted
{
    IdType targetId;
};

struct MealStarted
{
    IdType targetId;
};

struct SleepStarted
{
    IdType targetId;
};

struct RestStarted
{
    IdType targetId;
};

struct Suspend
{
    IdType targetId;
};

struct Resume
{
    IdType targetId;
};

using RoutineAIEvent = std::variant<WorkStarted, MealStarted, SleepStarted, Suspend, Resume, RestStarted>;

}  // namespace Components
}  // namespace GameEngine
