#pragma once
#include <Core/Fsm/Actions.h>

#include "../Context.h"
#include "../Events.h"

namespace GameEngine::Components::AI::Quests
{
class MoveState;
class WaitState;
class IdleState;

class DialogState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<StartDialogue, Utils::StateMachine::Update>,
                                       Utils::StateMachine::On<DialogEnd, Utils::StateMachine::TransitionTo<IdleState>>,
                                       Utils::StateMachine::On<Wait, Utils::StateMachine::TransitionTo<WaitState>>,
                                       Utils::StateMachine::On<MoveToTarget, Utils::StateMachine::TransitionTo<MoveState>>>
{
public:
    DialogState(Context&);
    void onEnter(const StartDialogue&);
    void update(const StartDialogue&);

private:
    void startDialog(const StartDialogue&);

private:
    Context& context;
};
}  // namespace GameEngine::Components::AI::Quests
