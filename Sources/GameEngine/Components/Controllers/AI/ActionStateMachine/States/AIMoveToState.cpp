#include "AIMoveToState.h"

#include <Math/GLM/GLMUtils.h>

#include "AIStateBase.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerContext.h"
#include "GameEngine/Objects/GameObject.h"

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
    startMoveTo(event);
}

void AIMoveToState::update(const MoveToTarget& event)
{
    startMoveTo(event);
}

void AIMoveToState::update(float)
{
    auto status = updateNavigation();
    if (status == AIStateBase::NavigationStatus::Done)
    {
        context_.controller.pushEventToQueue(MoveToTargetComplete{});
    }
}
}  // namespace Components
}  // namespace GameEngine
