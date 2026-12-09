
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
}

void ChaseState::onEnter(const TargetOutOfRange& event)
{
    LOG_DEBUG << "ChaseState: TargetOutOfRange event received. Target: " << (event.target ? event.target->GetName() : "null");

    target = event.target;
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
    if (isTargetEscape(distance))
        return;
    if (isTargetInAttackRange(distance))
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
bool ChaseState::isTargetInAttackRange(float distance) const
{
    const auto attackRange      = combatStateContext.controller.getMeleAttackRadius() * 0.75f;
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
        auto onFailure = [&, goName = combatStateContext.gameObject.GetName()]()
        {
            LOG_WARN << "[" << goName << "] Can not reach target, "
                     << " resend TargetOutOfRange";
            combatStateContext.controller.pushEventToQueue(TargetOutOfRange{.target = target});
        };

        combatStateContext.controller.pushEventToQueue(
            MoveToTarget{.target = target, .moveType = AIMoveType::RUN, .onFailure = onFailure});
        lastPositionSend = target->GetWorldTransform().GetPosition();
    }
}
}  // namespace Components
}  // namespace GameEngine
