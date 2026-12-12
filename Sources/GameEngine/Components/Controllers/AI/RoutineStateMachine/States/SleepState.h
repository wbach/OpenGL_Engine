#pragma once
#include <Core/Fsm/Actions.h>

#include "../RoutineCommon.h"

namespace GameEngine
{
namespace Components
{
class WorkState;
class RestState;
class EatState;
class SuspendedState;
struct RoutineContext;

class SleepState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<WorkStarted, Utils::StateMachine::TransitionTo<WorkState>>,
                                       Utils::StateMachine::On<MealStarted, Utils::StateMachine::TransitionTo<EatState>>,
                                       Utils::StateMachine::On<Suspend, Utils::StateMachine::TransitionTo<SuspendedState>>,
                                       Utils::StateMachine::On<Resume, Utils::StateMachine::TransitionTo<SleepState>>,
                                       Utils::StateMachine::On<RestStarted, Utils::StateMachine::TransitionTo<RestState>>>
{
public:
    SleepState(RoutineContext&);

    void onEnter();
    void update(float);

private:
    RoutineContext& context;
};
}  // namespace Components
}  // namespace GameEngine
