#pragma once
#include <TransactionId.h>
#include <Types.h>

#include <variant>

#include "PlayStateType.h"


namespace GameEngine
{
class GameObject;
struct MoveEvent
{
};
struct MoveForwardEvent
{
};
struct MoveBackwardEvent
{
};
struct MoveLeftEvent
{
};
struct MoveRightEvent
{
};
struct WalkChangeStateEvent
{
};
struct SprintStateChangeEvent
{
};
struct EndForwardMoveEvent
{
};
struct EndBackwardMoveEvent
{
};
struct EndMoveLeftEvent
{
};
struct EndMoveRightEvent
{
};
struct RotateLeftEvent
{
};
struct RotateRightEvent
{
};
struct RotateTargetEvent
{
    Quaternion target;
    TransactionId transactionId{0};
};
struct EndRotationEvent
{
    TransactionId transactionId{0};
};
struct JumpEvent
{
    float power{1.f};
};
struct JumpConfirmEvent
{
    float power{1.f};
};
struct DodgeDiveEvent
{
    float power{1.f};
};
struct DodgeForwardEvent
{
    float power{1.f};
};
struct DodgeBackwardEvent
{
    float power{1.f};
};
struct DodgeLeftEvent
{
    float power{1.f};
};
struct DodgeRightEvent
{
    float power{1.f};
};
struct DodgeEndEvent
{
};
struct AttackEvent
{
    GameObject* target{nullptr};
    std::function<void()> failureCallback{nullptr};
};
struct MeleeAttackEvent
{
    GameObject* target{nullptr};
};
struct RangeAttackEvent
{
    GameObject* target{nullptr};
};
struct EndAttackEvent
{
};
struct DeathEvent
{
};
struct WeaponStateEvent
{
};
struct EquipEndStateEvent
{
};
struct DisarmEndStateEvent
{
};
struct DrawArrowEvent
{
};
struct ReloadArrowEvent
{
};
struct AimStartEvent
{
};
struct AimStopEvent
{
};
struct CrouchChangeStateEvent
{
};
struct StartFallingEvent
{
};
struct GroundDetectionEvent
{
};

struct HurtEvent
{
    GameObject* sourceOfDamage{nullptr};
    float dmg{0.f};
};
struct AnimationPlayEndEvent
{
};
struct ChangeAnimEvent
{
    std::string name;
    Components::PlayStateType stateType;
};

struct StartDialogEvent
{
    enum class Role
    {
        Listener,
        Waiting,
        Speaker
    };
    Role role;
};

struct EndDialogEvent
{
};

using CharacterControllerEvent =
    std::variant<MoveEvent, MoveForwardEvent, MoveBackwardEvent, MoveLeftEvent, MoveRightEvent, WalkChangeStateEvent,
                 SprintStateChangeEvent, EndForwardMoveEvent, EndBackwardMoveEvent, RotateLeftEvent, RotateRightEvent,
                 RotateTargetEvent, EndRotationEvent, JumpEvent, JumpConfirmEvent, GroundDetectionEvent, AttackEvent,
                 MeleeAttackEvent, RangeAttackEvent, EndAttackEvent, DeathEvent, WeaponStateEvent, EquipEndStateEvent,
                 DisarmEndStateEvent, DrawArrowEvent, ReloadArrowEvent, AimStartEvent, AimStopEvent, EndMoveLeftEvent,
                 EndMoveRightEvent, CrouchChangeStateEvent, ChangeAnimEvent, StartFallingEvent, DodgeDiveEvent, DodgeForwardEvent,
                 DodgeBackwardEvent, DodgeLeftEvent, DodgeRightEvent, DodgeEndEvent, StartDialogEvent, EndDialogEvent,
                 AnimationPlayEndEvent, HurtEvent>;
}  // namespace GameEngine
