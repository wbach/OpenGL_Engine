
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

    if (auto targetCharaterComponent = target->GetComponent<CharacterController>())
    {
        if (not targetCharaterComponent->isAlive())
        {
            LOG_DEBUG << "Target is dead. Send TargetLostEvent";
            combatStateContext.controller.pushEventToQueue(TargetLostEvent{});
            return;
        }
    }

    const auto currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();
    const auto targetPos  = target->GetWorldTransform().GetPosition();

    const auto distance = glm::distance(currentPos, targetPos);

    if (distance > 10.f)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Target " << target->GetName() << " escape.";
        combatStateContext.controller.pushEventToQueue(TargetLost{});
        return;
    }

    const auto attackRange      = combatStateContext.controller.getMeleAttackRadius() * 0.75f;
    const auto stoppingDistance = GetStoppingDistance();

    const auto stoppingRange = attackRange + stoppingDistance;

    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] ChaseState: Current position: " << currentPos
              << ", Target position: " << targetPos << ", Distance: " << distance << ", Attack range: " << attackRange
              << ", Stopping distance: " << stoppingDistance << ", Stopping range: " << stoppingRange;

    if (distance <= stoppingRange)
    {
        LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] Reached stopping range of target: " << target->GetName()
                  << ", Sending TargetInMeleeRangeEvent to controller.";

        combatStateContext.controller.pushEventToQueue(TargetInMeleeRangeEvent{.target = target});

        if (isMoving)
        {
            combatStateContext.characterController.pushEventToQueue(EndForwardMoveEvent{});
            isMoving = false;
        }

        return;
    }

    auto& currentPath = combatStateContext.currentPath;
    pathUpdateTimer_ -= deltaTime;

    if (not combatStateContext.navigationManager.Raycast(currentPos, targetPos))
    {
        currentPath.clear();
        moveTo(targetPos);
    }
    else if (pathUpdateTimer_ <= 0.f)
    {
        pathUpdateTimer_ = (distance > 20.f) ? 0.6f : 0.3f;
        currentPath      = combatStateContext.navigationManager.CalculatePath(currentPos, targetPos);

        if (currentPath.size() > 1 and glm::distance(currentPos, currentPath[0]) < 0.5f)
        {
            currentPath.erase(currentPath.begin());
        }

        if (not currentPath.empty())
        {
            moveTo(currentPath[0]);
        }
    }
    else
    {
        if (not currentPath.empty())
        {
            moveTo(currentPath[0]);

            if (glm::distance(currentPos, currentPath[0]) < 0.5f)
            {
                currentPath.erase(currentPath.begin());
            }
        }
        else
        {
            pathUpdateTimer_ = 0.f;
        }
    }
}

void ChaseState::moveTo(const vec3& targetPos)
{
    LOG_DEBUG << "[" << combatStateContext.gameObject.GetName() << "] ChaseState: Moving to target position: " << targetPos;

    combatStateContext.characterController.pushEventToQueue(MoveForwardEvent{});
    isMoving = true;

    const auto currentPos = combatStateContext.gameObject.GetWorldTransform().GetPosition();

    auto direction = targetPos - currentPos;
    direction.y    = 0.0f;

    if (glm::length(direction) > 0.0001f)
    {
        auto targetRotation = Utils::calculateTargetRotation(glm::normalize(direction));
        combatStateContext.characterController.pushEventToQueue(RotateTargetEvent{targetRotation});
    }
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

}  // namespace Components
}  // namespace GameEngine
