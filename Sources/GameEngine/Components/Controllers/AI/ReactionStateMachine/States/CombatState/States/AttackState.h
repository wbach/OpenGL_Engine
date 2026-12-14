#pragma once
#include <Core/Fsm/Actions.h>
#include <TransactionId.h>

#include "../CombatStateContext.h"
#include "../CombatStateEvents.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"

namespace GameEngine
{
namespace Components
{
class ChaseState;
class AttackState
    : public Utils::StateMachine::Will<Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                                       Utils::StateMachine::On<TargetOutOfRange, Utils::StateMachine::TransitionTo<ChaseState>>,
                                       Utils::StateMachine::On<TargetInMeleeRangeEvent, Utils::StateMachine::Update>,
                                       Utils::StateMachine::On<TargetInRangeAttackRangeEvent, Utils::StateMachine::Update>>
{
public:
    AttackState(CombatStateContext&);
    ~AttackState();

    void onEnter();
    void onEnter(const TargetInMeleeRangeEvent&);
    void onEnter(const TargetInRangeAttackRangeEvent&);

    void update(float);

    void onLeave();

private:
    void processAttack();
    bool isFacingTarget(const GameObject&) const;
    bool isTargetTooHighOrLow(const GameObject&) const;
    std::optional<std::variant<MeleeAttackEvent, RangeAttackEvent>> getAttackEventBasedOnDistance(float) const;

private:
    CombatStateContext& combatStateContext;
    GameObject* target{nullptr};
    std::optional<IdType> characterControllerEventSubId;
    std::optional<TransactionId> rotationTransactionId;
};
}  // namespace Components
}  // namespace GameEngine
