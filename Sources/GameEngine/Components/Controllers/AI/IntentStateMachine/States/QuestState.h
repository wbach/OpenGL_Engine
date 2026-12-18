#pragma once
#include <Core/Fsm/Actions.h>

#include "../../ReactionStateMachine/ReactionAIEvents.h"
#include "../IntentStateEvents.h"
#include "../QuestStateMachine/Context.h"
#include "../QuestStateMachine/Events.h"
#include "../QuestStateMachine/StateMachine.h"

namespace GameEngine
{
namespace Components
{
class RoutineState;
class DeadState;
class ReactionState;
struct IntentContext;

class QuestState
    : public Utils::StateMachine::Will<Utils::StateMachine::On<AI::Quests::Event, Utils::StateMachine::Update>,
                                       Utils::StateMachine::On<QuestEnded, Utils::StateMachine::TransitionTo<RoutineState>>,
                                       Utils::StateMachine::On<EntityDiedEvent, Utils::StateMachine::TransitionTo<DeadState>>,
                                       Utils::StateMachine::On<ReactionAIEvent, Utils::StateMachine::TransitionTo<ReactionState>>,
                                       Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>>
{
public:
    QuestState(IntentContext&);

    void onEnter();
    void onEnter(const AI::Quests::Event&);
    void update(float);
    void update(const AI::Quests::Event&);
    void onLeave();

private:
    void handleEvent(const AI::Quests::Event&);

private:
    IntentContext& context;
    bool dialogIsStarted{false};

    std::unique_ptr<AI::Quests::Context> machineContext;
    std::unique_ptr<AI::Quests::StateMachine> stateMachine;
};
}  // namespace Components
}  // namespace GameEngine
