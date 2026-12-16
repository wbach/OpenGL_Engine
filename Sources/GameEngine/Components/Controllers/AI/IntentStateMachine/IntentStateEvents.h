#pragma once
#include <Types.h>

#include <variant>

namespace GameEngine
{
namespace Components
{
struct QuestEnded
{
};
struct ThreatEnded
{
};
struct EntityDiedEvent
{
};
using IntentAIEvent = std::variant<QuestEnded, ThreatEnded, EntityDiedEvent>;

}  // namespace Components
}  // namespace GameEngine
