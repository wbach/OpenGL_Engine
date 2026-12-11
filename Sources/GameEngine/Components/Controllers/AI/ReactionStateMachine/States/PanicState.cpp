#include "PanicState.h"

#include "../ReactionStateContext.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"

namespace GameEngine
{
namespace Components
{
PanicState::PanicState(ReactionStateContext& reactionStateContext)
    : reactionStateContext{reactionStateContext}
{
}
void PanicState::onEnter()
{
    const auto& currentPosition = reactionStateContext.gameObject.GetWorldTransform().GetPosition();

    auto& currentPath = reactionStateContext.currentPath;
    currentPath.clear();

    constexpr int maxAttempts      = 100;
    constexpr float escapeDistance = 100.0f;

    for (int attempt = 0; attempt < maxAttempts; ++attempt)
    {
        const float angle = getRandomFloat(0.0f, 2.0f * glm::pi<float>());

        vec3 direction{std::cos(angle), 0.0f, std::sin(angle)};
        targetPosition = currentPosition + direction * escapeDistance;

        currentPath = reactionStateContext.navigationManager.CalculatePath(currentPosition, *targetPosition);

        if (not currentPath.empty())
        {
            LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] Panic escape path found after " << attempt + 1
                      << " attempts. Target : " << *targetPosition;

            auto onFailure = [&, goName = reactionStateContext.gameObject.GetName(), pos = targetPosition]()
            {
                LOG_WARN << "[" << goName << "] Can not reach target position: " << pos << " resend PanicEvent";
                reactionStateContext.controller.pushEventToQueue(PanicEvent{});
            };

            reactionStateContext.controller.pushEventToQueue(
                MoveToTarget{.target = *targetPosition, .moveType = AIMoveType::SPRINT, .onFailure = onFailure});
            return;
        }
    }

    targetPosition.reset();
    LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] Panic: unable to find escape path";
}
void PanicState::update(float)
{
    if (targetPosition)
    {
        const auto& currentPosition = reactionStateContext.gameObject.GetWorldTransform().GetPosition();
        auto distance               = glm::distance(currentPosition, *targetPosition);

        LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] Distance to target: " << distance;
        if (distance < 1.0f)
        {
            LOG_DEBUG << "[" << reactionStateContext.gameObject.GetName() << "] Target reached. Sending ThreatCleared";
            reactionStateContext.controller.pushEventToQueue(ThreatCleared{});
        }
    }
}

void PanicState::update(const PanicEvent&)
{
    onEnter();
}
}  // namespace Components
}  // namespace GameEngine
