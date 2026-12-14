#include "CombatState.h"

#include <GameEngine/Components/Controllers/AI/AIController.h>
#include <GameEngine/Objects/GameObject.h>
#include <Logger/Log.h>

#include "../../ReactionStateContext.h"
#include "CombatStateEvents.h"

namespace GameEngine
{
namespace Components
{
CombatState::CombatState(ReactionStateContext& context)
    : reactionStateContext{context}
    , combatStateContext{new CombatStateContext{.gameObject          = reactionStateContext.gameObject,
                                                .controller          = reactionStateContext.controller,
                                                .navigationManager   = reactionStateContext.navigationManager,
                                                .characterController = reactionStateContext.characterController,
                                                .currentPath         = reactionStateContext.currentPath}}

{
}
CombatState::~CombatState()
{
    if (not combatStateContext)
        return;

    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "]";
    combatStateMachine.reset();
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] Done";
}
void CombatState::onEnter()
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "creating CombatStateMachine...";
    combatStateMachine = std::make_unique<CombatStateMachine>(
        "[" + reactionStateContext.gameObject.GetName() + "][CombatStateMachine]", CombatIdleState{},
        ChaseState{*combatStateContext}, AttackState{*combatStateContext}, DefenseState{});
}
void CombatState::onEnter(const DamageTaken& event)
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "DamageTaken";
    if (not event.target)
    {
        LOG_WARN << "[" << combatStateContext->gameObject.GetName() << "] "
                 << "Target is empty!";
        reactionStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    onEnter(*event.target);
}
void CombatState::onEnter(const TargetSpotted& event)
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "TargetSpotted! " << (event.target ? event.target->GetName() : "null");

    if (not event.target)
    {
        reactionStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    onEnter(*event.target);
}
void CombatState::update(float dt)
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "CombatState::update";

    if (combatStateMachine)
    {
        std::visit([&](auto statePtr) { statePtr->update(dt); }, combatStateMachine->currentState);
    }
    else
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] State Machinte not ready!";
    }
}
void CombatState::onLeave(const TargetLost&)
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "TargetLost";
    reactionStateContext.controller.pushEventToQueue(ThreatEnded{});
}
void CombatState::onLeave(const ThreatCleared&)
{
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "ThreatCleared";
    reactionStateContext.controller.pushEventToQueue(ThreatEnded{});
}
void CombatState::onLeave()
{
    combatStateMachine.reset();
}
void CombatState::onEnter(GameObject& target)
{
    if (not combatStateMachine)
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] State Machinte not ready!";
        return;
    }

    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "onEnter";
    const auto currentPos = reactionStateContext.gameObject.GetWorldTransform().GetPosition();
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "currentPos:  " << currentPos;
    const auto targetPos = target.GetWorldTransform().GetPosition();
    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "targetPos:  " << targetPos;
    const auto distance = glm::distance(currentPos, targetPos);

    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "distance:  " << distance;
    if (distance <= reactionStateContext.controller.getMeleeAttackRadius())
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
                  << "InAttack range : " << target.GetName();
        combatStateMachine->handle(TargetInMeleeRangeEvent{.target = &target});
        return;
    }

    auto maybeRangeAttackRadius = reactionStateContext.controller.getRangeAttackRadius();
    if (maybeRangeAttackRadius and distance <= maybeRangeAttackRadius.value())
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
                  << "InAttack range : " << target.GetName();
        combatStateMachine->handle(TargetInRangeAttackRangeEvent{.target = &target});
        return;
    }

    LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] "
              << "TargetOutOfRange : " << target.GetName();
    combatStateMachine->handle(TargetOutOfRange{.target = &target});
}
void CombatState::update(const CombatStateEvent& combatStateEvent)
{
    if (not combatStateMachine)
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] State Machinte not ready!";
        return;
    }

    auto passEventToMachine = [&](const auto& event)
    {
        LOG_DEBUG << "[" << combatStateContext->gameObject.GetName() << "] " << Utils::GetTypeName(event);
        combatStateMachine->handle(event);
    };
    std::visit(passEventToMachine, combatStateEvent);
}
}  // namespace Components
}  // namespace GameEngine
