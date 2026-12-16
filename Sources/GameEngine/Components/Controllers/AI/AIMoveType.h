#pragma once
#include <Types.h>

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

}  // namespace Components
}  // namespace GameEngine
