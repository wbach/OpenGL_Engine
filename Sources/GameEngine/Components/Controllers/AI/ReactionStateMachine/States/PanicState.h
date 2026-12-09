#pragma once
#include <Core/Fsm/Actions.h>

#include "../ReactionAIEvents.h"

namespace GameEngine
{
namespace Components
{
class PassiveState;
class CombatState;
class RetreatState;
struct ReactionStateContext;
struct PanicEvent;

class PanicState
    : public Utils::StateMachine::Will<Utils::StateMachine::On<ThreatCleared, Utils::StateMachine::TransitionTo<PassiveState>>,
                                       Utils::StateMachine::On<PathBlocked, Utils::StateMachine::TransitionTo<CombatState>>,
                                       Utils::StateMachine::On<PanicEvent, Utils::StateMachine::Update>,
                                       Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>>
{
public:
    PanicState(ReactionStateContext&);
    void onEnter();
    void update(float);
    void update(const PanicEvent&);

private:
    ReactionStateContext& reactionStateContext;
    std::optional<vec3> targetPosition;
};
}  // namespace Components
}  // namespace GameEngine
