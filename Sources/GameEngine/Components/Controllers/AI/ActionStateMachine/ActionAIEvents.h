#pragma once
#include <Types.h>

#include <functional>
#include <variant>

namespace GameEngine
{
class GameObject;
namespace Components
{
enum AIMoveType
{
    WALK,
    RUN,
    SPRINT
};

struct AIUpdateEvent
{
    float deltaTime = 0.0f;
};

struct TargetSpottedEvent
{
    GameObject& target;
};

struct TargetLostEvent
{
};

struct TargetInAttackRangeEvent
{
    GameObject& target;
};

struct TargetOutOfAttackRangeEvent
{
};

struct MoveToTargetEvent
{
    vec3 targetPosition{0.0f};
    AIMoveType moveType{AIMoveType::RUN};
    std::function<void(const vec3&)> onFailure;
};

struct TargetReachedEvent
{
};

struct CurrentTargetDiedEvent
{
};

struct NavigationPathCompletedEvent
{
};

using ActionAIEvent =
    std::variant<AIUpdateEvent, TargetSpottedEvent, TargetLostEvent, TargetInAttackRangeEvent, TargetOutOfAttackRangeEvent,
                 MoveToTargetEvent, TargetReachedEvent, CurrentTargetDiedEvent, NavigationPathCompletedEvent>;
}  // namespace Components
}  // namespace GameEngine
