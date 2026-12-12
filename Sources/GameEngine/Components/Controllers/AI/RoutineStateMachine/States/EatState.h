#pragma once
#include <Core/Fsm/Actions.h>

#include "../RoutineAIEvents.h"

namespace GameEngine
{
namespace Components
{
class WorkState;
class RestState;
class SleepState;
class SuspendedState;
struct RoutineContext;

class EatState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<WorkStarted, Utils::StateMachine::TransitionTo<WorkState>>,
                                       Utils::StateMachine::On<SleepStarted, Utils::StateMachine::TransitionTo<SleepState>>,
                                       Utils::StateMachine::On<Suspend, Utils::StateMachine::TransitionTo<SuspendedState>>,
                                       Utils::StateMachine::On<Resume, Utils::StateMachine::TransitionTo<EatState>>,
                                       Utils::StateMachine::On<RestStarted, Utils::StateMachine::TransitionTo<RestState>>>
{
public:
    EatState(RoutineContext&);

    void onEnter();
    void update(float);

private:
    RoutineContext& context;
    vec3 eatLocation{0, 0, 0};
};
}  // namespace Components
}  // namespace GameEngine
