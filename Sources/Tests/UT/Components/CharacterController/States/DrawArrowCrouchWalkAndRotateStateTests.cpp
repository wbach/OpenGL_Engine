#include "../CharacterControllerTests.h"

namespace
{
void prepareState(CharacterControllerTests& test)
{
    EXPECT_CALL(test.inputManagerMock, CalcualteMouseMove()).WillRepeatedly(Return(vec2i{0, 0}));
    EXPECT_CALL(*test.GetPhysicsApiMock(), SetRotation(test.rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));
    EXPECT_CALL(*test.GetPhysicsApiMock(), GetRotation(test.rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    EXPECT_CALL(*test.GetPhysicsApiMock(), GetVelocity(test.rigidbodyid)).WillRepeatedly(Return(vec3(0)));

    test.expectAnimsToBeSet({test.sut_->animationClipsNames_.disarmed.posture.stand.idle});
    test.triggerAndExpect<WeaponStateEvent>(
        {test.sut_->animationClipsNames_.armed.posture.stand.idle},
        {ADVANCED_TIME_TRANSITION_TIME, ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});

    test.triggerAndExpect<DrawArrowEvent>({test.sut_->animationClipsNames_.aim.draw});

    test.expectForwardVelocity(DEFAULT_WALK_SPEED);
    test.triggerAndExpect<MoveForwardEvent>(
        {test.sut_->animationClipsNames_.aim.draw, test.sut_->animationClipsNames_.armed.movement.walk.forward});
    test.triggerAndExpect<RotateRightEvent>(
        {test.sut_->animationClipsNames_.aim.draw, test.sut_->animationClipsNames_.armed.movement.walk.forward});
    test.triggerAndExpect<CrouchChangeStateEvent>(
        {test.sut_->animationClipsNames_.aim.draw, test.sut_->animationClipsNames_.armed.movement.crouch.forward});
}
}  // namespace

TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_CrouchChangeStateEvent)
{
    prepareState(*this);
    triggerAndExpect<CrouchChangeStateEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.walk.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_RotateLeft)
{
    prepareState(*this);
    triggerAndExpect<RotateLeftEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_RotateRight)
{
    prepareState(*this);
    triggerAndExpect<RotateRightEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_RotateTargetEvent)
{
    prepareState(*this);
    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    auto targetRotation = createRotaion(DEFAULT_TURN_SPEED, ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<RotateTargetEvent>(
        RotateTargetEvent{targetRotation.value_},
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_WeaponStateEvent)
{
    prepareState(*this);
    triggerAndExpect<WeaponStateEvent>(
        {sut_->animationClipsNames_.disarm.front(), sut_->animationClipsNames_.disarmed.movement.crouch.forward});

    expectRotationRight(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    expectRotationRight(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_AimStartEvent)
{
    prepareState(*this);
    triggerAndExpect<AimStartEvent>(
        {sut_->animationClipsNames_.aim.idle, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_AimStopEvent)
{
    prepareState(*this);
    triggerAndExpect<AimStopEvent>({sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_MoveForwardEvent)
{
    prepareState(*this);
    triggerAndExpect<MoveForwardEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_MoveBackwardEvent)
{
    prepareState(*this);
    expectNoMove();
    triggerAndExpect<MoveBackwardEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.posture.crouched.rotate.right},
        {Core::Time::Delta::zero(), Core::Time::Delta::zero()});
    expectForwardVelocity(-DEFAULT_BACKWARD_WALK_SPEED);
    triggerAndExpect<EndForwardMoveEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.backward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DeathEvent)
{
    prepareState(*this);
    triggerAndExpect<DeathEvent>({sut_->animationClipsNames_.armed.posture.crouched.death});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_SprintStateChangeEvent)
{
    prepareState(*this);
    expectForwardVelocity(DEFAULT_SPRINT_SPEED);
    triggerAndExpect<SprintStateChangeEvent>({sut_->animationClipsNames_.armed.sprint});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_WalkChangeStateEvent)
{
    prepareState(*this);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<WalkChangeStateEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_MoveLeftEvent)
{
    prepareState(*this);
    expectVelocity(VECTOR_FORWARD + VECTOR_LEFT, vec3(DEFAULT_WALK_LEFT_RIGHT_SPEED, 0.0, DEFAULT_WALK_SPEED));
    triggerAndExpect<MoveLeftEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_MoveRightEvent)
{
    prepareState(*this);
    expectVelocity(VECTOR_FORWARD + VECTOR_RIGHT, vec3(DEFAULT_WALK_LEFT_RIGHT_SPEED, 0.0, DEFAULT_WALK_SPEED));
    triggerAndExpect<MoveRightEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndRotationEvent)
{
    prepareState(*this);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<EndRotationEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndForwardMoveEvent)
{
    prepareState(*this);
    triggerAndExpect<EndForwardMoveEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.posture.crouched.rotate.right});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndBackwardMoveEvent)
{
    prepareState(*this);
    triggerAndExpect<EndForwardMoveEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.posture.crouched.rotate.right},
        {Core::Time::Delta::zero()});
    expectForwardVelocity(-DEFAULT_BACKWARD_WALK_SPEED);
    triggerAndExpect<MoveBackwardEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.movement.crouch.backward},
        {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<EndBackwardMoveEvent>(
        {sut_->animationClipsNames_.aim.draw, sut_->animationClipsNames_.armed.posture.crouched.rotate.right},
        {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_MoveEvent)
{
    prepareState(*this);
    // TODO: Implement MoveEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndMoveLeftEvent)
{
    prepareState(*this);
    // TODO: Implement EndMoveLeftEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndMoveRightEvent)
{
    prepareState(*this);
    // TODO: Implement EndMoveRightEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_JumpEvent)
{
    prepareState(*this);
    // TODO: Implement JumpEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_JumpConfirmEvent)
{
    prepareState(*this);
    // TODO: Implement JumpConfirmEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeDiveEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeDiveEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeForwardEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeForwardEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeBackwardEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeBackwardEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeLeftEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeLeftEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeRightEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeRightEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DodgeEndEvent)
{
    prepareState(*this);
    // TODO: Implement DodgeEndEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_AttackEvent)
{
    prepareState(*this);
    // TODO: Implement AttackEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndAttackEvent)
{
    prepareState(*this);
    // TODO: Implement EndAttackEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EquipEndStateEvent)
{
    prepareState(*this);
    // TODO: Implement EquipEndStateEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DisarmEndStateEvent)
{
    prepareState(*this);
    // TODO: Implement DisarmEndStateEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_DrawArrowEvent)
{
    prepareState(*this);
    // TODO: Implement DrawArrowEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_ReloadArrowEvent)
{
    prepareState(*this);
    // TODO: Implement ReloadArrowEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_StartFallingEvent)
{
    prepareState(*this);
    triggerAndExpect<StartFallingEvent>({sut_->animationClipsNames_.armed.falling});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_GroundDetectionEvent)
{
    prepareState(*this);
    // TODO: Implement GroundDetectionEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_HurtEvent)
{
    prepareState(*this);
    triggerAndExpect<HurtEvent>({sut_->animationClipsNames_.armed.posture.crouched.hurt});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_AnimationPlayEndEvent)
{
    prepareState(*this);
    // TODO: Implement AnimationPlayEndEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_ChangeAnimEvent)
{
    prepareState(*this);
    // TODO: Implement ChangeAnimEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_StartDialogEvent)
{
    prepareState(*this);
    expectNoMove();
    expectNoRotation();

    triggerAndExpect({sut_->animationClipsNames_.disarm.front()}, {ADVANCED_TIME_TRANSITION_TIME},
                     StartDialogEvent{.role = StartDialogEvent::Role::Listener});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.dialog.listen});
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_EndDialogEvent)
{
    prepareState(*this);
    // TODO: Implement EndDialogEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_RotateLeftEvent)
{
    prepareState(*this);
    // TODO: Implement RotateLeftEvent test
}
TEST_F(CharacterControllerTests, DrawArrowCrouchWalkAndRotate_RotateRightEvent)
{
    prepareState(*this);
    // TODO: Implement RotateRightEvent test
}
