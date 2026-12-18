#pragma once
#include <Core/Fsm/Actions.h>

#include "../Context.h"
#include "../Events.h"

namespace GameEngine::Components::AI::Quests
{
class DialogState;
class IdleState;
class WaitState;

class MoveState : public Utils::StateMachine::Will<
                      Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                      Utils::StateMachine::On<StartDialogue, Utils::StateMachine::TransitionTo<DialogState>>,
                      Utils::StateMachine::On<Wait, Utils::StateMachine::TransitionTo<WaitState>>,
                      Utils::StateMachine::On<MoveToTargetComplete, Utils::StateMachine::TransitionTo<IdleState>>>
{
public:
    MoveState(Context&);
    void onEnter(const MoveToTarget&);

private:
    Context& context;
};
}  // namespace GameEngine::Components::AI::Quests
