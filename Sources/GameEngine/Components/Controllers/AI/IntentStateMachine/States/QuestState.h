#pragma once
#include <Core/Fsm/Actions.h>

#include "../../ReactionStateMachine/ReactionAIEvents.h"
#include "../IntentStateEvents.h"
#include "../QuestEvents.h"

namespace GameEngine
{
namespace Components
{
class RoutineState;
class DeadState;
class ReactionState;
struct IntentContext;

class QuestState
    : public Utils::StateMachine::Will<Utils::StateMachine::On<QuestEvent, Utils::StateMachine::Update>,
                                       Utils::StateMachine::On<QuestEnded, Utils::StateMachine::TransitionTo<RoutineState>>,
                                       Utils::StateMachine::On<EntityDiedEvent, Utils::StateMachine::TransitionTo<DeadState>>,
                                       Utils::StateMachine::On<ReactionAIEvent, Utils::StateMachine::TransitionTo<ReactionState>>,
                                       Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>>
{
public:
    QuestState(IntentContext&);
    void onEnter();
    void onEnter(const QuestEvent&);
    void update(float);
    void update(const QuestEvent&);
    void onLeave();

private:
    void handleEvent(const QuestEvent&);
    void StartDialog(const QuestStartDialogue&);

private:
    IntentContext& context;
    bool dialogIsStarted{false};
};
}  // namespace Components
}  // namespace GameEngine
