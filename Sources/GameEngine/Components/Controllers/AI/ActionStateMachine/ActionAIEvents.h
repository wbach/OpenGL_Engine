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

using AIMoveTarget = std::variant<vec3, GameObject*>;

struct MoveToTarget
{
    AIMoveTarget target;
    AIMoveType moveType{AIMoveType::RUN};
    std::function<void(const vec3&)> onFailure;
};

struct MoveToTargetComplete
{
};

using ActionAIEvent = std::variant<MoveToTarget, MoveToTargetComplete>;
}  // namespace Components
}  // namespace GameEngine
