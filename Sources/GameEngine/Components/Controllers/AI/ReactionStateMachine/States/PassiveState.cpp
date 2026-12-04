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
    LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] "
              << "ThreatCleared recv, send ThreatEnded";
    reactionStateContext.controller.pushEventToQueue(ThreatEnded{});
}
void PassiveState::onEnter(const TargetLost&)
{
    LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] "
              << "TargetLost recv, send ThreatEnded";
    reactionStateContext.controller.pushEventToQueue(ThreatEnded{});
}
void PassiveState::onEnter()
{
    LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] ";
}
void PassiveState::update(float)
{
}
}  // namespace Components
}  // namespace GameEngine
