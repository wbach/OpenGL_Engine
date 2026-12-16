#pragma once
#include <Types.h>

#include <functional>
#include <variant>

#include "GameEngine/Components/Controllers/AI/AIMoveType.h"

namespace GameEngine
{
class GameObject;
namespace Components
{

struct MoveToTarget
{
    AIMoveTarget target;
    AIMoveType moveType{AIMoveType::RUN};

    std::function<void()> onFailure;
};

struct MoveToTargetComplete
{
};

using ActionAIEvent = std::variant<MoveToTarget, MoveToTargetComplete>;
}  // namespace Components
}  // namespace GameEngine
