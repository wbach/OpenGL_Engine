
#include "AttackState.h"

#include <Containers/Variant.h>
#include <Math/GLM/GLMUtils.h>
#include <Utils/Utils.h>

#include <algorithm>
#include <cmath>

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Objects/GameObject.h"

namespace GameEngine
{
namespace Components
{
namespace
{
constexpr float HeightDifferenceThresholdMultiplier = 0.5f;
constexpr float DirectionEpsilon                    = 1e-6f;
}  // namespace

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
                                   processAttack();
                               },
                               [&](const GameEngine::EndRotationEvent& event)
                               {
                                   if (event.transactionId == InvalidTransactionId)
                                   {
                                       LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                                                 << "] Not related EndRotationEvent received";
                                       return;
                                   }

                                   if (rotationTransactionId != event.transactionId)
                                   {
                                       LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                                                 << "] Not related EndRotationEvent received";
                                       return;
                                   }

                                   LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] EndRotationEvent received";
                                   rotationTransactionId.reset();
                                   processAttack();
                               },
                               [&](const auto& e) { LOG_DEBUG << Utils::GetTypeName(e); }},
                       event);
        });
}

void AttackState::onEnter(const TargetInMeleeRangeEvent& event)
{
    target = event.target;
    processAttack();
}

void AttackState::onEnter(const TargetInRangeAttackRangeEvent& event)
{
    target = event.target;
    processAttack();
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

void AttackState::processAttack()
{
    if (not target)
    {
        LOG_WARN << "[" << combatStateContext.gameObject.GetName() << "] Target is empty!";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    if (auto targetCharacterComponent = target->GetComponent<CharacterController>())
    {
        if (not targetCharacterComponent->isAlive())
        {
            LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName()
                      << " is dead. Send TargetLost.";
            combatStateContext.controller.pushEventToQueue(TargetLost{});
            return;
        }

        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName() << " is alive";
    }

    const auto& currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();
    const auto& targetPos  = target->GetWorldTransform().GetPosition();

    const auto distance   = glm::distance(currentPos, targetPos);
    auto maybeAttackEvent = getAttackEventBasedOnDistance(distance);
    if (not maybeAttackEvent)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target is out of range.";
        combatStateContext.controller.pushEventToQueue(TargetOutOfRange{.target = target});
        return;
    }

    // Check whether the target is on a sufficiently similar height level.
    if (isTargetTooHighOrLow(*target))
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target is out of range due to height difference.";
        combatStateContext.controller.pushEventToQueue(TargetOutOfRange{.target = target});
        return;
    }

    if (not isFacingTarget(*target))
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                  << "] Character is not facing target. Target name: " << target->GetName() << ", Sending RotateTargetEvent.";

        const auto direction      = glm::normalize(targetPos - currentPos);
        const auto targetRotation = Utils::calculateTargetRotation(direction);

        rotationTransactionId = TransactionIdPool::Generate();

        LOG_DEBUG << "Character is not facing target. Sending RotateTargetEvent. "
                  << "rotationTransactionId = " << rotationTransactionId;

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
              << ", Melee attack radius: " << combatStateContext.controller.getMeleeAttackRadius() << ", Range attack radius: "
              << (combatStateContext.controller.getRangeAttackRadius()
                      ? std::to_string(combatStateContext.controller.getRangeAttackRadius().value())
                      : "N/A")
              << ", Target: " << target->GetName();

    // TO DO: if separete events MeleeAttackEvent and RangeAttackEvent will be handle properly by  CharacterController
    std::visit(
        visitor{
            [&](const MeleeAttackEvent&) { LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Melee attack"; },
            [&](const RangeAttackEvent&) { LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Range attack"; },
        },
        *maybeAttackEvent);

    combatStateContext.characterController.pushEventToQueue(
        AttackEvent{.target = target, .failureCallback = std::move(failureCallback)});
}

bool AttackState::isTargetTooHighOrLow(const GameObject& target) const
{
    const auto ownRb    = combatStateContext.gameObject.GetComponent<Rigidbody>();
    const auto targetRb = target.GetComponent<Rigidbody>();

    if (not ownRb or not targetRb)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                  << "] Cannot check target height difference. Missing Rigidbody.";

        return false;
    }

    const auto ownBB    = ownRb->getBoundingBox();
    const auto targetBB = targetRb->getBoundingBox();

    if (not ownBB or not targetBB)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                  << "] Cannot check target height difference. Missing bounding box.";

        return false;
    }

    const auto ownHeight    = ownBB->size().y;
    const auto targetHeight = targetBB->size().y;

    const auto maxHeightDifference = std::min(ownHeight, targetHeight) * HeightDifferenceThresholdMultiplier;
    const auto heightDifference    = std::abs(targetBB->center().y - ownBB->center().y);

    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Height difference: " << heightDifference
              << ", Max allowed height difference: " << maxHeightDifference << ", Own height: " << ownHeight
              << ", Target height: " << targetHeight;

    return heightDifference > maxHeightDifference;
}

bool AttackState::isFacingTarget(const GameObject& target) const
{
    const auto halfFovRadians = glm::radians(combatStateContext.controller.getAttackFovDegrees() * 0.5f);
    const auto dotThreshold   = glm::cos(halfFovRadians);

    const auto& transform = combatStateContext.gameObject.GetWorldTransform();
    const auto& rotation  = transform.GetRotation().value_;

    auto forward = rotation * VECTOR_FORWARD;
    forward.y    = 0.f;
    forward      = glm::normalize(forward);

    auto direction = target.GetWorldTransform().GetPosition() - transform.GetPosition();
    direction.y    = 0.f;

    const auto forwardLength   = glm::length(forward);
    const auto directionLength = glm::length(direction);

    // If there is no horizontal direction to compare, facing the target is not meaningful.
    if (forwardLength <= DirectionEpsilon or directionLength <= DirectionEpsilon)
    {
        return true;
    }

    forward /= forwardLength;
    direction /= directionLength;

    const auto dot   = glm::dot(forward, direction);
    const auto angle = glm::degrees(glm::acos(glm::clamp(dot, -1.f, 1.f)));

    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Horizontal angle to target: " << angle << " degrees";

    return dot >= dotThreshold;
}

std::optional<std::variant<MeleeAttackEvent, RangeAttackEvent>> AttackState::getAttackEventBasedOnDistance(float distance) const
{
    const auto meleeAttackRadius = combatStateContext.controller.getMeleeAttackRadius();
    if (distance <= meleeAttackRadius)
    {
        return MeleeAttackEvent{};
    }

    const auto maybeRangeAttackRadius = combatStateContext.controller.getRangeAttackRadius();
    if (maybeRangeAttackRadius and distance <= maybeRangeAttackRadius.value())
    {
        return RangeAttackEvent{};
    }
    return std::nullopt;
}
}  // namespace Components
}  // namespace GameEngine
