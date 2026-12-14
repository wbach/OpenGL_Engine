#pragma once
#include <Core/Fsm/Actions.h>

#include "AIStateBase.h"

namespace GameEngine
{
namespace Components
{
class AIAmbientState;

class AIReturnState : public AIStateBase,
                      public Utils::StateMachine::Will<
                          Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                          Utils::StateMachine::On<MoveToTargetComplete, Utils::StateMachine::TransitionTo<AIAmbientState>>>
{
public:
    AIReturnState(AIControllerContext&);

    using AIStateBase::onEnter;
    using AIStateBase::onLeave;

    void onEnter();
    void update(float);
};
}  // namespace Components
}  // namespace GameEngine
