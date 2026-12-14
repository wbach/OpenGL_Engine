
#include "ChaseState.h"

#include <Math/GLM/GLMUtils.h>

#include <algorithm>
#include <cmath>
#include <limits>

#include "../CombatStateEvents.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"

namespace GameEngine
{
namespace Components
{
namespace
{
constexpr float FirstAttackThresholdPercentage  = 0.75f;
constexpr float SecondAttackThresholdPercentage = 0.95f;

bool isSamePosition(const glm::vec3& pos, const std::optional<glm::vec3>& optPos, float epsilon = 0.001f)
{
    if (not optPos.has_value())
    {
        return false;
    }

    return glm::all(glm::epsilonEqual(pos, *optPos, epsilon));
}
}  // namespace

ChaseState::ChaseState(CombatStateContext& combatStateContext)
    : combatStateContext{combatStateContext}
{
}

void ChaseState::onEnter()
{
    recoveryAttempts   = 0;
    stuckTimer         = 0.f;
    progressCheckTimer = 0.f;
    lastPositionSend.reset();
}

void ChaseState::onEnter(const TargetOutOfRange& event)
{
    LOG_DEBUG << "ChaseState: TargetOutOfRange event received. Target: " << (event.target ? event.target->GetName() : "null");

    target = event.target;

    if (target)
        resetProgressTracking(calculateDistance());
}

void ChaseState::update(float deltaTime)
{
    if (not target)
    {
        LOG_WARN << "[" << combatStateContext.gameObject.GetName()
                 << "] ChaseState: Target is null. Sending TargetLost event to controller.";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    if (not isTargetStillAlive())
        return;

    const auto distance = calculateDistance();
    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Distance : " << distance;

    if (isTargetEscape(distance))
        return;

    if (isTargetInAttackRange(distance, FirstAttackThresholdPercentage))
        return;

    if (updateProgressTracking(deltaTime, distance))
        return;

    sendMoveToEventIfCharacterPosIsChanged();
}

float ChaseState::GetStoppingDistance() const
{
    auto rigidBody = combatStateContext.gameObject.GetComponent<Rigidbody>();

    if (not rigidBody)
    {
        LOG_WARN << "[" << combatStateContext.gameObject.GetName() << "] ChaseState: Rigidbody component not found";
        return 0.f;
    }
    return rigidBody->CalculateStoppingDistance();
}

bool ChaseState::isTargetStillAlive() const
{
    if (auto targetCharaterComponent = target->GetComponent<CharacterController>())
    {
        if (not targetCharaterComponent->isAlive())
        {
            LOG_DEBUG << "Target is dead. Send TargetLost";
            combatStateContext.controller.pushEventToQueue(TargetLost{});
            return false;
        }
    }
    return true;
}

bool ChaseState::isTargetEscape(float distance) const
{
    if (distance > 10.f)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName() << " escape.";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return true;
    }
    return false;
}
bool ChaseState::isTargetInAttackRange(float distance, float percentage) const
{
    const auto attackRange      = combatStateContext.controller.getMeleeAttackRadius() * percentage;
    const auto stoppingDistance = GetStoppingDistance();
    const auto stoppingRange    = attackRange + stoppingDistance;

    if (distance <= stoppingRange)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Reached stopping range of target: " << target->GetName()
                  << ", Sending TargetInMeleeRangeEvent to controller.";

        combatStateContext.controller.pushEventToQueue(TargetInMeleeRangeEvent{.target = target});
        combatStateContext.controller.pushEventToQueue(MoveToTargetComplete{});
        return true;
    }

    return false;
}
float ChaseState::calculateDistance() const
{
    const auto targetPos  = target->GetWorldTransform().GetPosition();
    const auto currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();
    return glm::distance(currentPos, targetPos);
}
void ChaseState::sendMoveToEventIfCharacterPosIsChanged()
{
    if (not isSamePosition(target->GetWorldTransform().GetPosition(), lastPositionSend))
    {
        sendMoveToEvent();
    }
    else
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName()
                  << ", target pos not change, target name: " << target->GetName();
    }
}
bool ChaseState::updateProgressTracking(float deltaTime, float distance)
{
    progressCheckTimer += deltaTime;

    if (progressCheckTimer < ProgressCheckInterval)
        return false;

    progressCheckTimer = 0.f;

    const auto progress = lastDistance - distance;
    if (progress >= MinimumProgress)
    {
        stuckTimer       = 0.f;
        recoveryAttempts = 0;
    }
    else
    {
        stuckTimer += ProgressCheckInterval;
    }

    lastDistance = distance;

    if (stuckTimer >= StuckTimeout)
    {
        handleStuck();
        return true;
    }

    return false;
}
void ChaseState::handleStuck()
{
    stuckTimer = 0.f;
    LOG_WARN << "[" << combatStateContext.gameObject.GetName()
             << "] ChaseState: Stuck while chasing target: " << target->GetName();

    const auto distance = calculateDistance();
    if (isTargetInAttackRange(distance, SecondAttackThresholdPercentage))
        return;

    if (recoveryAttempts >= MaxRecoveryAttempts)
    {
        LOG_WARN << "[" << combatStateContext.gameObject.GetName()
                 << "] ChaseState: Max recovery attempts reached. Abandoning target.";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }
    ++recoveryAttempts;

    resetProgressTracking(distance);
    sendMoveToEvent();
}
void ChaseState::sendMoveToEvent()
{
    auto onFailure =
        [controller = &combatStateContext.controller, goName = combatStateContext.gameObject.GetName(), targetPtr = target]()
    {
        LOG_WARN << "[" << goName << "] Cannot reach target, resend TargetOutOfRange";
        controller->pushEventToQueue(TargetOutOfRange{.target = targetPtr});
    };

    combatStateContext.controller.pushEventToQueue(
        MoveToTarget{.target = target, .moveType = AIMoveType::RUN, .onFailure = onFailure});
    lastPositionSend = target->GetWorldTransform().GetPosition();
}
void ChaseState::resetProgressTracking(float distance)
{
    stuckTimer         = 0.f;
    progressCheckTimer = 0.f;
    lastDistance       = distance;
}
}  // namespace Components
}  // namespace GameEngine
