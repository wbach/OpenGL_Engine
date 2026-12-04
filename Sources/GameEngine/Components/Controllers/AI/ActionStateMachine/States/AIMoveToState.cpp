#include "AIMoveToState.h"

#include <Math/GLM/GLMUtils.h>

#include "AIStateBase.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerContext.h"

namespace GameEngine
{
namespace Components
{
AIMoveToState::AIMoveToState(AIControllerContext& context)
    : AIStateBase{context}
{
}
void AIMoveToState::onEnter(const MoveToTarget& event)
{
    startMoveTo(event.targetPosition, event.moveType);
}

void AIMoveToState::update(const MoveToTarget& event)
{
    startMoveTo(event.targetPosition, event.moveType);
}

void AIMoveToState::update(float)
{
    if (updateNavigation() != AIStateBase::NavigationStatus::InProgress)
    {
        context_.controller.pushEventToQueue(MoveToTargetComplete{});
    }
}
}  // namespace Components
}  // namespace GameEngine
