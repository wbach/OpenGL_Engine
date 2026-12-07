#include "AIStateBase.h"

#include <Containers/Variant.h>
#include <Math/GLM/GLMUtils.h>

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerContext.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/States/MoveStateBase.h"
#include "GameEngine/Components/Controllers/CharacterController/States/Run.h"
#include "GameEngine/Components/Controllers/CharacterController/States/Sprint.h"
#include "GameEngine/Components/Controllers/CharacterController/States/Walk.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"

namespace GameEngine
{
namespace Components
{
AIStateBase::AIStateBase(AIControllerContext& context)
    : context_{context}
{
}
void AIStateBase::onEnter()
{
    context_.currentPath.clear();
}
void AIStateBase::onLeave()
{
    context_.currentPath.clear();
    context_.characterController.pushEventToQueue(EndForwardMoveEvent{});
}
AIStateBase::NavigationStatus AIStateBase::updateNavigation()
{
    if (context_.currentPath.empty())
    {
        return NavigationStatus::Failed;
    }

    const auto currentPos   = context_.gameObject.GetWorldTransform().GetPosition();
    const auto nextWaypoint = context_.currentPath.front();

    const auto toTarget = vec2(nextWaypoint.x - currentPos.x, nextWaypoint.z - currentPos.z);
    const auto distance = glm::length(toTarget);

    if (distance < 0.5f)
    {
        context_.currentPath.erase(context_.currentPath.begin());

        if (context_.currentPath.empty())
        {
            return NavigationStatus::Done;
        }
        return NavigationStatus::InProgress;
    }

    auto direction = nextWaypoint - currentPos;
    direction.y    = 0.0f;
    if (glm::length(direction) > 0.0001f)
    {
        auto targetRotation = Utils::calculateTargetRotation(glm::normalize(direction));
        context_.characterController.pushEventToQueue(RotateTargetEvent{targetRotation});
    }

    auto isMoving = context_.characterController.isCurrentStateTagged<MoveStateBase>();
    if (not isMoving)
    {
        context_.characterController.pushEventToQueue(MoveForwardEvent{});

        if (requestedMoveType_ == AIMoveType::WALK)
        {
            context_.characterController.pushEventToQueue(WalkChangeStateEvent{});
        }
        else if (requestedMoveType_ == AIMoveType::SPRINT)
        {
            context_.characterController.pushEventToQueue(SprintStateChangeEvent{});
        }
    }
    else
    {
        if (requestedMoveType_ == AIMoveType::WALK)
        {
            if (not context_.characterController.isCurrentStateTagged<Walk>())
            {
                context_.characterController.pushEventToQueue(WalkChangeStateEvent{});
            }
        }
        else if (requestedMoveType_ == AIMoveType::RUN)
        {
            if (context_.characterController.isCurrentStateTagged<Walk>())
            {
                context_.characterController.pushEventToQueue(WalkChangeStateEvent{});
            }
            else if (context_.characterController.isCurrentStateTagged<Sprint>())
            {
                context_.characterController.pushEventToQueue(SprintStateChangeEvent{});
            }
        }
        else
        {
            if (context_.characterController.isCurrentStateTagged<Walk>())
            {
                context_.characterController.pushEventToQueue(WalkChangeStateEvent{});
            }
            else if (context_.characterController.isCurrentStateTagged<Run>())
            {
                context_.characterController.pushEventToQueue(SprintStateChangeEvent{});
            }
        }
    }
    return NavigationStatus::InProgress;
}

void AIStateBase::startMoveTo(const AIMoveTarget& target, AIMoveType moveType)
{
    requestedMoveType_   = moveType;
    auto& navManager     = context_.navigationManager;
    const auto& startPos = context_.gameObject.GetWorldTransform().GetPosition();

    INavigationProvider::IgnoredGameObjects ignoredList = {context_.gameObject.GetId()};

    vec3 targetPosition(startPos);
    std::visit(visitor{[&](const vec3& position) { targetPosition = position; },
                       [&](GameObject* target)
                       {
                           ignoredList.push_back(target->GetId());
                           targetPosition = target->GetWorldTransform().GetPosition();
                       }},
               target);

    if (context_.navigationManager.Raycast(startPos, targetPosition, ignoredList))
    {
        context_.currentPath = {targetPosition};
    }
    else
    {
        context_.currentPath = navManager.CalculatePath(context_.gameObject, startPos, targetPosition);
    }

    if (context_.currentPath.empty())
    {
        LOG_WARN << context_.gameObject.GetName()
                 << ": AIController, Could not find path to target! targetPosition : " << targetPosition;
    }
}
}  // namespace Components
}  // namespace GameEngine
