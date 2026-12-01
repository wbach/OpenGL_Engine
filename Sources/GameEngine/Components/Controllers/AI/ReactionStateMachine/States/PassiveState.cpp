#include "PassiveState.h"

#include "../ReactionStateContext.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"

namespace GameEngine
{
namespace Components
{
PassiveState::PassiveState(ReactionStateContext& reactionStateContext)
    : reactionStateContext(reactionStateContext)
{
}
void PassiveState::onEnter(const ThreatCleared&)
{
    reactionStateContext.controller.pushEventToQueue(ThreatEnded{});
}
void PassiveState::onEnter()
{
}
void PassiveState::update(float)
{
}
}  // namespace Components
}  // namespace GameEngine
