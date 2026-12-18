#pragma once
#include <Core/Fsm/Actions.h>

#include "../Events.h"

namespace GameEngine::Components::AI::Quests
{
class DialogState;
class MoveState;

class WaitState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<Resume, Utils::StateMachine::BackToPreviousState>,
                                       Utils::StateMachine::On<StartDialogue, Utils::StateMachine::TransitionTo<DialogState>>,
                                       Utils::StateMachine::On<MoveToTarget, Utils::StateMachine::TransitionTo<MoveState>>>
{
public:
    WaitState();
    void onEnter();
};
}  // namespace GameEngine::Components::AI::Quests
