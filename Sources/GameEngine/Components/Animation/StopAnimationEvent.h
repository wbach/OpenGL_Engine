#pragma once
#include <optional>
#include <string>

namespace GameEngine
{
namespace Components
{
struct StopAnimationEvent
{
    std::optional<std::string> jointGroupName;
};
}  // namespace Components
}  // namespace GameEngine
