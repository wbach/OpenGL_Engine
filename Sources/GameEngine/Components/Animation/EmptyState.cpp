#include "EmptyState.h"

#include <Logger/Log.h>

#include "AnimationTransition.h"
#include "StateMachine.h"

namespace GameEngine
{
namespace Components
{
EmptyState::EmptyState(Context &context)
    : AnimationStateBase{context}
{
    LOG_DEBUG << "[" << context.owner << "] Enter to EmptyState";
}
bool EmptyState::update(float)
{
    return false;
}
void EmptyState::handle(const ChangeAnimationEvent &event)
{
    context_.machine.transitionTo<AnimationTransition>(context_, event.info, event.startTime, event.onTransitionEnd);
}
void EmptyState::handle(const StopAnimationEvent &)
{
    LOG_WARN << "[" << context_.owner << "] StopAnimationEvent on EmptyState?";
}

std::vector<std::string> EmptyState::getCurrentAnimation() const
{
    return {};
}
}  // namespace Components
}  // namespace GameEngine
