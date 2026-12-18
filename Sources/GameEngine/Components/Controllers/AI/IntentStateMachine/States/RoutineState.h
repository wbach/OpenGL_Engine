#pragma once
#include <Core/Fsm/Actions.h>

#include "../../ReactionStateMachine/ReactionAIEvents.h"
#include "../IntentStateEvents.h"
#include "../QuestStateMachine/Events.h"

namespace GameEngine
{
namespace Components
{
class QuestState;
class DeadState;
class ReactionState;

struct IntentContext;

class RoutineState
    : public Utils::StateMachine::Will<Utils::StateMachine::On<AI::Quests::Event, Utils::StateMachine::TransitionTo<QuestState>>,
                                       Utils::StateMachine::On<EntityDiedEvent, Utils::StateMachine::TransitionTo<DeadState>>,
                                       Utils::StateMachine::On<ReactionAIEvent, Utils::StateMachine::TransitionTo<ReactionState>>,
                                       Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>>
{
public:
    RoutineState(IntentContext&);

    void onEnter();
    void onLeave();
    void update(float);

private:
    IntentContext& intentContext;
};
}  // namespace Components
}  // namespace GameEngine
