#pragma once
#include <Core/Fsm/Actions.h>

#include "AIStateBase.h"

namespace GameEngine
{
namespace Components
{
class AIAmbientState;

class AIMoveToState : public AIStateBase,
                      public Utils::StateMachine::Will<
                          Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                          Utils::StateMachine::On<MoveToTarget, Utils::StateMachine::Update>,
                          Utils::StateMachine::On<MoveToTargetComplete, Utils::StateMachine::TransitionTo<AIAmbientState>>>
{
public:
    AIMoveToState(AIControllerContext&);

    using AIStateBase::onEnter;
    using AIStateBase::onLeave;

    void onEnter(const MoveToTarget&);
    void update(const MoveToTarget&);
    void update(float);
};
}  // namespace Components
}  // namespace GameEngine
