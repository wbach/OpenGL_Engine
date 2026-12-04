#include "RoutineState.h"

#include "../../RoutineComponent.h"
#include "../../RoutineStateMachine/RoutineAIEvents.h"
#include "../IntentContext.h"
#include "GameEngine/Objects/GameObject.h"

namespace GameEngine
{
namespace Components
{
RoutineState::RoutineState(IntentContext& context)
    : intentContext(context)
{
    LOG_DEBUG << "[" << intentContext.gameObject.GetName() << "]";
}
void RoutineState::onEnter()
{
    if (intentContext.routineComponent)
    {
        LOG_DEBUG << "[" << intentContext.gameObject.GetName() << "] Resume";
        intentContext.routineComponent->HandleEvent(Resume{});
    }
    else
    {
        LOG_WARN << "[" << intentContext.gameObject.GetName() << "] routineComponent not set";
    }
}
void RoutineState::update(float)
{
}
void RoutineState::onLeave()
{
    if (intentContext.routineComponent)
    {
        LOG_DEBUG << "[" << intentContext.gameObject.GetName() << "] Suspend";
        intentContext.routineComponent->HandleEvent(Suspend{});
    }
    else
    {
        LOG_WARN << "[" << intentContext.gameObject.GetName() << "] routineComponent not set";
    }
}
}  // namespace Components
}  // namespace GameEngine
