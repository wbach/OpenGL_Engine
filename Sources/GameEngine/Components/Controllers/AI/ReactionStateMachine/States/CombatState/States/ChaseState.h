#pragma once
#include <Core/Fsm/Actions.h>

#include "../CombatStateContext.h"
#include "../CombatStateEvents.h"

namespace GameEngine
{
class GameObject;

namespace Components
{
struct TargetOutOfRange;
class AttackState;

class ChaseState : public Utils::StateMachine::Will<
                       Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                       Utils::StateMachine::On<TargetOutOfRange, Utils::StateMachine::Update>,
                       Utils::StateMachine::On<TargetInMeleeRangeEvent, Utils::StateMachine::TransitionTo<AttackState>>,
                       Utils::StateMachine::On<TargetInRangeAttackRangeEvent, Utils::StateMachine::TransitionTo<AttackState>>>
{
public:
    ChaseState(CombatStateContext&);

    void onEnter();
    void onEnter(const TargetOutOfRange&);
    void update(float);

private:
    void moveTo(const vec3&);
    float GetStoppingDistance() const;
    bool isTargetStillAlive() const;
    bool isTargetEscape(float) const;
    bool isTargetInAttackRange(float, float) const;
    float calculateDistance() const;
    void sendMoveToEventIfCharacterPosIsChanged();

    bool updateProgressTracking(float, float);
    void resetProgressTracking(float distance);
    void handleStuck();
    void sendMoveToEvent();

private:
    CombatStateContext& combatStateContext;
    GameObject* target{nullptr};
    float pathUpdateTimer_{-1.f};
    bool isMoving{false};
    std::optional<vec3> lastPositionSend;

    static constexpr float StuckTimeout           = 2.0f;
    static constexpr float ProgressCheckInterval  = 0.25f;
    static constexpr float MinimumProgress        = 0.05f;
    static constexpr uint32_t MaxRecoveryAttempts = 3;
    float lastDistance{std::numeric_limits<float>::max()};
    uint32_t recoveryAttempts{0};
    float stuckTimer{0.f};
    float progressCheckTimer{0.f};
};
}  // namespace Components
}  // namespace GameEngine
