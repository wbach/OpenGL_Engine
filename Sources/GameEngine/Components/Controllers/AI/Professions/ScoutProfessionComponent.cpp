#include "ScoutProfessionComponent.h"

#include <Common/Transform.h>
#include <Logger/Log.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include <cmath>
#include <cstdlib>

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerEvents.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Gameplay/CharacterStats/CharacterStatsComponent.h"
#include "GameEngine/Narrative/FactionManager.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Scene.hpp"
namespace GameEngine
{
namespace Components
{
namespace
{
constexpr char CSTR_PATROL_RADIUS[]      = "patrolRadius";
constexpr char CSTR_ARRIVAL_THRESHOLD[]  = "arrivalThreshold";
constexpr char CSTR_MAX_PATROL_TIME[]    = "maxPatrolTime";
constexpr char CSTR_SPAWNPOS_AS_ORIGIN[] = "useSpawnPositionAsOrgin";
constexpr char CSTR_DETECTION_RADIUS[]   = "detectionRadius";
constexpr char CSTR_TARGETING_MODE[]     = "targetingMode";
}  // namespace

REGISTER_COMPONENT(ScoutProfessionComponent)

ScoutProfessionComponent::ScoutProfessionComponent(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
{
}

ScoutProfessionComponent::~ScoutProfessionComponent()
{
}

void ScoutProfessionComponent::Start()
{
    hasActiveTarget_    = false;
    currentTargetTimer_ = 0;
}
void ScoutProfessionComponent::ExecuteWork(IdType targetId)
{
    if (not controller)
    {
        LOG_WARN << thisObject_.GetName() << ". ScoutProfessionComponent: controller is null!";
        return;
    }

    vec3 workLocation{thisObject_.GetWorldTransform().GetPosition()};
    if (auto maybeTargetGameObject = componentContext_.scene_.GetGameObject(targetId))
    {
        workLocation = maybeTargetGameObject->GetWorldTransform().GetPosition();
    }

    const auto& currentPosition = thisObject_.GetWorldTransform().GetPosition();
    LOG_DEBUG << thisObject_.GetName() << ". ScoutProfessionComponent: ExecuteWork called. currentPosition: " << currentPosition
              << ", workLocation: " << workLocation << ", currentPatrolTarget_: " << currentPatrolTarget_
              << ", hasActiveTarget_: " << hasActiveTarget_ << ", currentTargetTimer_: " << currentTargetTimer_
              << ", maxPatrolTime: " << maxPatrolTime;

    if (useSpawnPositionAsOrgin and not spawnPosition)
    {
        spawnPosition = currentPosition;
    }

    if (hasActiveTarget_)
    {
        currentTargetTimer_ += Core::Time::Sec(componentContext_.time_.deltaTime);
    }

    const bool isStuckOrTimedOut = (currentTargetTimer_ >= maxPatrolTime);

    if (not hasActiveTarget_ or HasReachedTarget(currentPosition, currentPatrolTarget_) or isStuckOrTimedOut)
    {
        if (isStuckOrTimedOut)
        {
            LOG_WARN << "[" << thisObject_.GetName()
                     << "]. ScoutProfessionComponent: Unit stuck or timed out! Forcing new patrol target. currentPosition: "
                     << currentPosition << " old target position: " << currentPatrolTarget_
                     << ", distance = " << glm::distance(currentPosition, currentPatrolTarget_)
                     << " | arrivalThreshold : " << arrivalThreshold;
        }

        currentTargetTimer_ = 0.0f;

        GenerateNewPatrolTarget(spawnPosition.value_or(workLocation));

        auto onFailure = [&]()
        {
            LOG_WARN << "[" << thisObject_.GetName() << "] Can not reach currentPatrolTarget_: " << currentPatrolTarget_;
            Stop();
        };
        controller->pushEventToQueue(
            MoveToTarget{.target = currentPatrolTarget_, .moveType = AIMoveType::WALK, .onFailure = onFailure});
        LOG_DEBUG << "[" << thisObject_.GetName() << "] MoveToTarget : " << currentPatrolTarget_;
    }

    runPerceptionCheck();
}
void ScoutProfessionComponent::Stop()
{
    hasActiveTarget_    = false;
    currentTargetTimer_ = 0;
}

void ScoutProfessionComponent::GenerateNewPatrolTarget(const vec3& origin)
{
    const auto& currentPosition = thisObject_.GetWorldTransform().GetPosition();

    const float minRadius                 = patrolRadius * 0.3f;
    const float minDistanceFromCurrentPos = arrivalThreshold * 2.0f;
    const float minDistanceSq             = minDistanceFromCurrentPos * minDistanceFromCurrentPos;

    vec3 candidateTarget = origin;
    int maxAttempts      = 10;

    do
    {
        auto randomAngle    = (static_cast<float>(std::rand()) / RAND_MAX) * 2.0f * 3.14159f;
        auto randomDistance = minRadius + (static_cast<float>(std::rand()) / RAND_MAX) * (patrolRadius - minRadius);

        candidateTarget.x = origin.x + std::cos(randomAngle) * randomDistance;
        candidateTarget.y = origin.y;
        candidateTarget.z = origin.z + std::sin(randomAngle) * randomDistance;

        auto dx     = candidateTarget.x - currentPosition.x;
        auto dy     = candidateTarget.y - currentPosition.y;
        auto dz     = candidateTarget.z - currentPosition.z;
        auto distSq = (dx * dx) + (dy * dy) + (dz * dz);

        if (distSq >= minDistanceSq)
        {
            break;
        }

        maxAttempts--;
    } while (maxAttempts > 0);

    currentPatrolTarget_ = candidateTarget;
    hasActiveTarget_     = true;
}

void ScoutProfessionComponent::runPerceptionCheck()
{
    LOG_DEBUG << "[" << thisObject_.GetName()
              << "]. ScoutProfessionComponent: Running perception check. detectionRadius: " << detectionRadius;

    if (auto target = getClosestTarget(detectionRadius))
    {
        LOG_DEBUG << "[" << thisObject_.GetName()
                  << "]. ScoutProfessionComponent: Target detected: " << target->getParentGameObject().GetName()
                  << " at position: " << target->getParentGameObject().GetWorldTransform().GetPosition() << " | distance: "
                  << glm::distance(target->getParentGameObject().GetWorldTransform().GetPosition(),
                                   thisObject_.GetWorldTransform().GetPosition())
                  << " | detectionRadius: " << detectionRadius << " | targetingMode: " << magic_enum::enum_name(targetingMode)
                  << " sending TargetSpotted event to controller.";
        controller->pushEventToQueue(TargetSpotted{.target = &target->GetParentGameObject()});
    }
}

bool ScoutProfessionComponent::HasReachedTarget(const vec3& currentPosition, const vec3& targetPosition) const
{
    const float distanceSquared = glm::distance(currentPosition, targetPosition);
    return distanceSquared < arrivalThreshold;
}

void ScoutProfessionComponent::read(const TreeNode& input)
{
    ::Read(input.getChild(CSTR_PATROL_RADIUS), patrolRadius);
    ::Read(input.getChild(CSTR_ARRIVAL_THRESHOLD), arrivalThreshold);
    ::Read(input.getChild(CSTR_SPAWNPOS_AS_ORIGIN), useSpawnPositionAsOrgin);
    ::Read(input.getChild(CSTR_MAX_PATROL_TIME), maxPatrolTime);
    ::Read(input.getChild(CSTR_DETECTION_RADIUS), detectionRadius);
    ::Read(input.getChild(CSTR_TARGETING_MODE), targetingMode);
}
void ScoutProfessionComponent::write(TreeNode& node) const
{
    ::write(node.addChild(CSTR_PATROL_RADIUS), patrolRadius);
    ::write(node.addChild(CSTR_ARRIVAL_THRESHOLD), arrivalThreshold);
    ::write(node.addChild(CSTR_SPAWNPOS_AS_ORIGIN), useSpawnPositionAsOrgin);
    ::write(node.addChild(CSTR_MAX_PATROL_TIME), maxPatrolTime);
    ::write(node.addChild(CSTR_DETECTION_RADIUS), detectionRadius);
    ::write(node.addChild(CSTR_TARGETING_MODE), targetingMode);
}

CharacterStatsComponent* ScoutProfessionComponent::getClosestTarget(float radius)
{
    CharacterStatsComponent* result{nullptr};
    auto all = componentContext_.componentController_.GetAllActiveComponentsOfType<CharacterStatsComponent>();

    LOG_DEBUG << "[" << thisObject_.GetName() << "]. ScoutProfessionComponent: getClosestTarget. radius: " << radius
              << ", all.size(): " << all.size();

    auto minDistance{radius};
    for (auto& characterStatsComponent : all)
    {
        const auto& targetObject = characterStatsComponent->GetParentGameObject();
        if (targetObject.GetId() == thisObject_.GetId())
        {
            LOG_DEBUG << "[" << thisObject_.GetName() << "]. ScoutProfessionComponent: Skipping self in perception check.";
            continue;
        }

        if (not isHostile(*characterStatsComponent))
        {
            LOG_DEBUG << "[" << thisObject_.GetName()
                      << "]. ScoutProfessionComponent: Skipping non-hostile target: " << targetObject.GetName();
            continue;
        }

        if (auto targetCharaterComponent = targetObject.GetComponent<CharacterController>())
        {
            if (not targetCharaterComponent->isAlive())
            {
                LOG_DEBUG << "[" << thisObject_.GetName()
                          << "]. ScoutProfessionComponent: Skipping. Target is dead: " << targetObject.GetName();
                continue;
            }
        }

        auto distance =
            glm::distance(targetObject.GetWorldTransform().GetPosition(), thisObject_.GetWorldTransform().GetPosition());

        if (distance < minDistance)
        {
            minDistance = distance;
            result      = characterStatsComponent;
        }
        else
        {
            LOG_DEBUG << "[" << thisObject_.GetName() << "]. ScoutProfessionComponent: Target " << targetObject.GetName()
                      << " is out of range. distance: " << distance << ", minDistance: " << minDistance;
        }
    }
    return result;
}
bool ScoutProfessionComponent::isHostile(const CharacterStatsComponent& targetStats) const
{
    LOG_DEBUG << "[" << thisObject_.GetName()
              << "]. ScoutProfessionComponent: isHostile check. Target: " << targetStats.getParentGameObject().GetName()
              << ", Target faction: " << targetStats.faction << " (" << targetStats.general.faction
              << "), Self faction: " << characterStats->faction << " (" << characterStats->general.faction << ")"
              << " targetingMode: " << magic_enum::enum_name(targetingMode);

    if (not characterStats)
    {
        return false;
    }

    if (targetingMode == AITargetingMode::None)
    {
        return false;
    }
    else if (targetingMode == AITargetingMode::AttackEverythingExceptSameRace)
    {
        return characterStats->general.faction != targetStats.general.faction;
    }
    // else if (targetingMode == AITargetingMode::AttackOnlyHumans)
    // {
    //     return targetStats.general.faction == "Human";
    // }
    // else if (targetingMode == AITargetingMode::HumanStandard)
    // {
    //     return characterStats->general.faction == "Human" and targetStats.general.faction != "Human";
    // }
    // else if (targetingMode == AITargetingMode::GuildStrict)
    // {

    // }

    const auto attitude =
        componentContext_.factionManager.getAttitude(characterStats->general.faction, targetStats.general.faction);

    return attitude == Attitude::Hostile;
}
}  // namespace Components
}  // namespace GameEngine
