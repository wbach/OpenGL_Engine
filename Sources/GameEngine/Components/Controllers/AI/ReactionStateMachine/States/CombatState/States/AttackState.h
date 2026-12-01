#pragma once
#include <Core/Fsm/Actions.h>

#include "../CombatStateContext.h"
#include "../CombatStateEvents.h"

namespace GameEngine
{
namespace Components
{
struct EndAttackEvent;
class ChaseState;
class AttackState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<TargetOutOfRange, Utils::StateMachine::TransitionTo<ChaseState>>,
                                       Utils::StateMachine::On<TargetInMeleeRangeEvent, Utils::StateMachine::Update>,
                                       Utils::StateMachine::On<TargetInRangeAttackRangeEvent, Utils::StateMachine::Update>>
{
public:
    AttackState(CombatStateContext&);

    void onEnter();
    void onEnter(const TargetInMeleeRangeEvent&);
    void onEnter(const TargetInRangeAttackRangeEvent&);

    void update(float);

    void onLeave();

private:
    void sendAttackEventToController();

private:
    CombatStateContext& combatStateContext;
    GameObject* target{nullptr};
    IdType characterControllerEventSubId;
};
}  // namespace Components
}  // namespace GameEngine
