#pragma once
#include <Types.h>

#include <variant>

#include "RoutineAIEvents.h"

namespace GameEngine
{
class GameObject;

namespace Components
{
namespace Routine
{
using Location          = std::variant<vec3, GameObject*>;
using AnimationClipName = std::string;
}  // namespace Routine
}  // namespace Components
}  // namespace GameEngine
