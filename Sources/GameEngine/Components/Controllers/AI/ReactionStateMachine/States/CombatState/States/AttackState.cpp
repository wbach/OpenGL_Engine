#include "AttackState.h"

#include <Containers/Variant.h>
#include <Math/GLM/GLMUtils.h>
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
AttackState::~AttackState()
{
    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "]";
    onLeave();
}
void AttackState::onEnter()
{
    target = nullptr;
    rotationTransactionId.reset();

    characterControllerEventSubId = combatStateContext.characterController.subscribeForEvent(
        [this](const auto& event)
        {
            std::visit(visitor{[&](const GameEngine::EndAttackEvent&)
                               {
                                   LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] EndAttackEvent received";
                                   sendAttackEventToController();
                               },
                               [&](const GameEngine::EndRotationEvent& event)
                               {
                                   if (event.transactionId == InvalidTransactionId)
                                   {
                                       LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                                                 << "] Not releated EndRotationEvent received";
                                       return;
                                   }

                                   if (rotationTransactionId != event.transactionId)
                                   {
                                       LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                                                 << "] Not releated EndRotationEvent received";
                                       return;
                                   }

                                   rotationTransactionId.reset();
                                   LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] EndRotationEvent received";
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
    if (characterControllerEventSubId)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] unsubscribeForEvent in characterController";
        combatStateContext.characterController.unsubscribeForEvent(*characterControllerEventSubId);
        characterControllerEventSubId.reset();
    }

    target = nullptr;
    rotationTransactionId.reset();
}

void AttackState::sendAttackEventToController()
{
    if (not target)
    {
        LOG_WARN << "[" << combatStateContext.gameObject.GetName() << "] Target is empty!";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    if (auto targetCharaterComponent = target->GetComponent<CharacterController>())
    {
        if (not targetCharaterComponent->isAlive())
        {
            LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName()
                      << " is dead. Send TargetLost. ";
            combatStateContext.controller.pushEventToQueue(TargetLost{});
            return;
        }
        else
        {
            LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName() << " is alive";
        }
    }

    const auto& currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();
    const auto& targetPos  = target->GetWorldTransform().GetPosition();
    const auto distance    = glm::distance(currentPos, targetPos);

    if (not isFacingTarget(*target))
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                  << "] Character is not facing target. Target name: " << target->GetName() << ", Sending RotateTargetEvent.";

        const auto direction      = glm::normalize(targetPos - currentPos);
        const auto targetRotation = Utils::calculateTargetRotation(direction);

        rotationTransactionId = TransactionIdPool::Generate();

        LOG_DEBUG << "Character is not facing target. Sending RotateTargetEvent. rotationTransactionId = "
                  << rotationTransactionId;

        combatStateContext.characterController.pushEventToQueue(
            RotateTargetEvent{.target = targetRotation, .transactionId = *rotationTransactionId});
        return;
    }

    auto failureCallback = [this]()
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Attack failed.";
        combatStateContext.controller.pushEventToQueue(PanicEvent{});
    };

    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] AttackState: Current position: " << currentPos
              << ", Target position: " << targetPos << ", Distance: " << distance
              << ", Melee attack radius: " << combatStateContext.controller.getMeleAttackRadius() << ", Range attack radius: "
              << (combatStateContext.controller.getRangeAttackRadius()
                      ? std::to_string(combatStateContext.controller.getRangeAttackRadius().value())
                      : "N/A")
              << ", Target: " << target->GetName();

    if (distance <= combatStateContext.controller.getMeleAttackRadius())
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] mele attack";

        combatStateContext.characterController.pushEventToQueue(AttackEvent{
            .target          = target,
            .failureCallback = std::move(
                failureCallback)});  // TO DO: MeleAttackEvent{.target = target}); When implemented in CharacterController
        return;
    }

    auto maybeRangeAttackRadius = combatStateContext.controller.getRangeAttackRadius();
    if (maybeRangeAttackRadius and distance <= maybeRangeAttackRadius.value())
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Range attack";
        combatStateContext.characterController.pushEventToQueue(AttackEvent{
            .target          = target,
            .failureCallback = std::move(
                failureCallback)});  // TO DO: RangeAttackEvent{.target = target}); When implemented in CharacterController
        return;
    }

    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target is out of range.";
    combatStateContext.controller.pushEventToQueue(TargetOutOfRange{.target = target});
}
bool AttackState::isFacingTarget(const GameObject& target) const
{
    const auto halfFovRadians = glm::radians(combatStateContext.controller.getAttackFovDegrees() * 0.5f);
    const auto dotThreshold   = glm::cos(halfFovRadians);

    const auto& rotation = combatStateContext.gameObject.GetWorldTransform().GetRotation().value_;
    const auto forward   = glm::normalize(rotation * VECTOR_FORWARD);

    auto direction = target.GetWorldTransform().GetPosition() - combatStateContext.gameObject.GetWorldTransform().GetPosition();
    direction      = glm::normalize(direction);

    return glm::dot(forward, direction) >= dotThreshold;
}
}  // namespace Components
}  // namespace GameEngine
