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

struct MoveToTarget
{
    vec3 targetPosition{0.0f};
    AIMoveType moveType{AIMoveType::RUN};
    std::function<void(const vec3&)> onFailure;
};

struct MoveToTargetComplete
{
};

using ActionAIEvent = std::variant<MoveToTarget, MoveToTargetComplete>;
}  // namespace Components
}  // namespace GameEngine
