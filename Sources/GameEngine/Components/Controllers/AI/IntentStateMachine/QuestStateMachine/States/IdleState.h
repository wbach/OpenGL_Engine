#pragma once
#include <Core/Fsm/Actions.h>

#include "../Events.h"

namespace GameEngine::Components::AI::Quests
{
class DialogState;
class MoveState;
class WaitState;

class IdleState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<StartDialogue, Utils::StateMachine::TransitionTo<DialogState>>,
                                       Utils::StateMachine::On<Wait, Utils::StateMachine::TransitionTo<WaitState>>,
                                       Utils::StateMachine::On<MoveToTarget, Utils::StateMachine::TransitionTo<MoveState>>>
{
public:
    IdleState();
    void onEnter();
};
}  // namespace GameEngine::Components::AI::Quests
