#include "AIReturnState.h"

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerContext.h"
#include "Logger/Log.h"

namespace GameEngine
{
namespace Components
{
AIReturnState::AIReturnState(AIControllerContext& context)
    : AIStateBase{context}
{
}
void AIReturnState::onEnter()
{
    LOG_DEBUG << "anchorPosition_ : " << context_.anchorPosition_;

    startMoveTo(MoveToTarget{.target = context_.anchorPosition_ + vec3(0, 0.05, 0), .moveType = AIMoveType::WALK});
}
void AIReturnState::update(float)
{
    if (updateNavigation() != AIStateBase::NavigationStatus::InProgress)
    {
        LOG_DEBUG << "NavigationPathCompletedEvent";
        context_.controller.pushEventToQueue(MoveToTargetComplete{});
    }
}
}  // namespace Components
}  // namespace GameEngine
