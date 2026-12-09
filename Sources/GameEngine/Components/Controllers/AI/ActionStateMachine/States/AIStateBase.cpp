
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

namespace
{
constexpr float waypointReachDistance = 0.5f;
constexpr float lookAheadDistance     = 2.0f;
constexpr float directionEpsilon      = 0.0001f;

float smoothStep(float t)
{
    return t * t * (3.0f - 2.0f * t);
}
}  // namespace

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

vec3 AIStateBase::calculateMovementDirection(const vec3& currentPos) const
{
    const auto& path = context_.currentPath;

    auto p1 = path[0];
    p1.y = currentPos.y;

    auto toP1 = p1 - currentPos;
    const auto distanceToP1 = glm::length(toP1);

    auto direction = toP1;

    if (path.size() > 1)
    {
        auto p2 = path[1];
        p2.y = currentPos.y;

        auto toP2 = p2 - currentPos;

        const auto t = glm::clamp(
            1.0f - distanceToP1 / lookAheadDistance,
            0.0f,
            1.0f
        );

        const auto smoothT = smoothStep(t);

        direction = glm::mix(
            glm::normalize(toP1),
            glm::normalize(toP2),
            smoothT
        );
    }

    return glm::length(direction) > directionEpsilon
               ? glm::normalize(direction)
               : vec3(0.0f);
}

AIStateBase::NavigationStatus AIStateBase::updateNavigation()
{
    if (context_.currentPath.empty())
    {
        return NavigationStatus::Failed;
    }

    const auto currentPos   = context_.gameObject.GetWorldTransform().GetPosition();
    const auto nextWaypoint = context_.currentPath.front();

    const auto toTarget = vec2(
        nextWaypoint.x - currentPos.x,
        nextWaypoint.z - currentPos.z
    );

    const auto distance = glm::length(toTarget);

    if (distance < waypointReachDistance)
    {
        context_.currentPath.erase(context_.currentPath.begin());

        if (context_.currentPath.empty())
        {
            return NavigationStatus::Done;
        }

        return NavigationStatus::InProgress;
    }

    const auto direction = calculateMovementDirection(currentPos);

    if (glm::length(direction) > directionEpsilon)
    {
        auto targetRotation = Utils::calculateTargetRotation(direction);

        context_.characterController.pushEventToQueue(
            RotateTargetEvent{targetRotation}
        );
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

void AIStateBase::startMoveTo(const MoveToTarget& event)
{
    requestedMoveType_ = event.moveType;

    auto& navManager     = context_.navigationManager;
    const auto& startPos = context_.gameObject.GetWorldTransform().GetPosition();

    INavigationProvider::IgnoredGameObjects ignoredList = {
        context_.gameObject.GetId()
    };

    vec3 targetPosition(startPos);

    std::visit(
        visitor{
            [&](const vec3& position)
            {
                targetPosition = position;
            },
            [&](GameObject* target)
            {
                ignoredList.push_back(target->GetId());
                targetPosition = target->GetWorldTransform().GetPosition();
            }
        },
        event.target
    );

    if (context_.navigationManager.Raycast(startPos, targetPosition, ignoredList))
    {
        context_.currentPath = {targetPosition};
    }
    else
    {
        context_.currentPath = navManager.CalculatePath(
            context_.gameObject,
            startPos,
            targetPosition
        );
    }

    if (context_.currentPath.empty())
    {
        LOG_WARN << context_.gameObject.GetName()
                 << ": AIController, Could not find path to target! targetPosition : "
                 << targetPosition;

        if (event.onFailure)
        {
            event.onFailure();
        }
    }
}

}  // namespace Components
}  // namespace GameEngine
