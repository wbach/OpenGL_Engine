#include "AttackState.h"

#include <Containers/Variant.h>
#include <Utils/Utils.h>

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Objects/GameObject.h"

namespace GameEngine
{
namespace Components
{
AttackState::AttackState(CombatStateContext& combatStateContext)
    : combatStateContext{combatStateContext}
{
}
void AttackState::onEnter()
{
    characterControllerEventSubId = combatStateContext.characterController.subscribeForEvent(
        [this](const auto& event)
        {
            std::visit(visitor{[&](const GameEngine::EndAttackEvent&)
                               {
                                   LOG_DEBUG << "EndAttackEvent recevied";
                                   sendAttackEventToController();
                               },
                               [&](const auto& e) { LOG_DEBUG << Utils::GetTypeName(e); }},
                       event);
        });
}
void AttackState::onEnter(const TargetInMeleeRangeEvent& event)
{
    target = event.target;
    sendAttackEventToController();
}
void AttackState::onEnter(const TargetInRangeAttackRangeEvent& event)
{
    target = event.target;
    sendAttackEventToController();
}
void AttackState::update(float)
{
}
void AttackState::onLeave()
{
    combatStateContext.characterController.unsubscribeForEvent(characterControllerEventSubId);
    target = nullptr;
}

void AttackState::sendAttackEventToController()
{
    if (not target)
    {
        LOG_WARN << "Target is empty!";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    if (auto targetCharaterComponent = target->GetComponent<CharacterController>())
    {
        if (not targetCharaterComponent->isAlive())
        {
            LOG_DEBUG << "Target is dead. Send TargetLost";
            combatStateContext.controller.pushEventToQueue(TargetLost{});
            return;
        }
        else
        {
            LOG_DEBUG << "Target is alive";
        }
    }

    const auto& currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();
    const auto& targetPos  = target->GetWorldTransform().GetPosition();
    const auto distance    = glm::distance(currentPos, targetPos);

    auto failureCallback = [this]()
    {
        LOG_DEBUG << "Attack failed.";
        combatStateContext.controller.pushEventToQueue(PanicEvent{});
    };

    LOG_DEBUG << "AttackState: Current position: " << currentPos << ", Target position: " << targetPos
              << ", Distance: " << distance << ", Melee attack radius: " << combatStateContext.controller.getMeleAttackRadius()
              << ", Range attack radius: "
              << (combatStateContext.controller.getRangeAttackRadius()
                      ? std::to_string(combatStateContext.controller.getRangeAttackRadius().value())
                      : "N/A")
              << ", Target: " << target->GetName();

    if (distance <= combatStateContext.controller.getMeleAttackRadius())
    {
        LOG_DEBUG << "mele attack";
        combatStateContext.characterController.pushEventToQueue(AttackEvent{
            .target          = target,
            .failureCallback = std::move(
                failureCallback)});  // TO DO: MeleAttackEvent{.target = target}); When implemented in CharacterController
        return;
    }

    auto maybeRangeAttackRadius = combatStateContext.controller.getRangeAttackRadius();
    if (maybeRangeAttackRadius and distance <= maybeRangeAttackRadius.value())
    {
        LOG_DEBUG << "Range attack";
        combatStateContext.characterController.pushEventToQueue(AttackEvent{
            .target          = target,
            .failureCallback = std::move(
                failureCallback)});  // TO DO: RangeAttackEvent{.target = target}); When implemented in CharacterController
        return;
    }

    LOG_DEBUG << "Target is out of range.";
    combatStateContext.controller.pushEventToQueue(TargetOutOfRange{.target = target});
}
}  // namespace Components
}  // namespace GameEngine
