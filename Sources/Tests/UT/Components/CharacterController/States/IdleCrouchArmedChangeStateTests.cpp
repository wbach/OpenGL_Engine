#include "../CharacterControllerTests.h"

namespace
{
void prepareState(CharacterControllerTests& test)
{
    test.expectAnimsToBeSet({test.sut_->animationClipsNames_.disarmed.posture.stand.idle});
    test.triggerAndExpect<CrouchChangeStateEvent>({test.sut_->animationClipsNames_.disarmed.posture.crouched.idle});
    test.triggerAndExpect<WeaponStateEvent>(
        {test.sut_->animationClipsNames_.equip.front(), test.sut_->animationClipsNames_.armed.posture.crouched.idle});
}
}  // namespace

TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_CrouchChangeStateEvent)
{
    prepareState(*this);
    triggerAndExpect<CrouchChangeStateEvent>({sut_->animationClipsNames_.equip.front()});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(Core::Time::Delta::zero());
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.posture.stand.idle});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DeathEvent)
{
    prepareState(*this);
    triggerAndExpect<DeathEvent>({sut_->animationClipsNames_.disarmed.posture.crouched.death});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EquipEndStateEvent)
{
    prepareState(*this);
    triggerAndExpect<EquipEndStateEvent>({sut_->animationClipsNames_.armed.posture.crouched.idle},
                                         {ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DisarmEndStateEvent)
{
    prepareState(*this);
    triggerAndExpect<DisarmEndStateEvent>({sut_->animationClipsNames_.disarmed.posture.crouched.idle},
                                          {ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_MoveForwardEvent)
{
    prepareState(*this);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<MoveForwardEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.movement.crouch.forward});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_MoveBackwardEvent)
{
    prepareState(*this);
    expectForwardVelocity(-DEFAULT_WALK_SPEED);
    triggerAndExpect<MoveBackwardEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.movement.crouch.forward});
    expectRootboneRotation(VECTOR_BACKWARD);
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_MoveLeftEvent)
{
    prepareState(*this);
    expectVelocity(VECTOR_LEFT, vec3(DEFAULT_WALK_SPEED, 0.0, 0));
    triggerAndExpect<MoveLeftEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.movement.crouch.forward});
    expectRootboneRotation(VECTOR_LEFT);
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_MoveRightEvent)
{
    prepareState(*this);
    expectVelocity(VECTOR_RIGHT, vec3(DEFAULT_WALK_SPEED, 0.0, 0));
    triggerAndExpect<MoveRightEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.movement.crouch.forward});
    expectRootboneRotation(VECTOR_RIGHT);
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_RotateLeftEvent)
{
    prepareState(*this);
    expectRotationLeft();
    triggerAndExpect<RotateLeftEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.posture.crouched.rotate.left});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_RotateRightEvent)
{
    prepareState(*this);
    expectRotationRight();
    triggerAndExpect<RotateRightEvent>(
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.posture.crouched.rotate.right});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_RotateTargetEvent)
{
    prepareState(*this);
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    auto targetRotation = createRotaion(DEFAULT_TURN_SPEED, ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<RotateTargetEvent>(
        RotateTargetEvent{targetRotation.value_},
        {sut_->animationClipsNames_.equip.front(), sut_->animationClipsNames_.armed.posture.crouched.rotate.right});
}
// TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DrawArrowEvent)
//{
//    prepareState(*this);
//    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.equip.front(),
//    sut_->animationClipsNames_.armed.posture.crouched.idle}); Update(ADVANCED_TIME_CLIP_TIME);
//    Update(ADVANCED_TIME_TRANSITION_TIME);
//    expectAnimsToBeSet({sut_->animationClipsNames_.aim.draw});
//}
// TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_AimStopEvent)
//{
//    prepareState(*this);
//    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.equip.front(),
//    sut_->animationClipsNames_.armed.posture.crouched.idle});
//    triggerAndExpect<AimStopEvent>({sut_->animationClipsNames_.equip.front(),
//    sut_->animationClipsNames_.armed.posture.crouched.idle}); Update(ADVANCED_TIME_CLIP_TIME);
//    Update(ADVANCED_TIME_TRANSITION_TIME);
//    expectAnimsToBeSet({sut_->animationClipsNames_.armed.posture.crouched.idle});
//}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_MoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_WalkChangeStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_SprintStateChangeEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndForwardMoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndBackwardMoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndMoveLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndMoveRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndRotationEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_JumpEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_JumpConfirmEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeDiveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeForwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeBackwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_DodgeEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_AttackEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndAttackEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_WeaponStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_ReloadArrowEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_AimStartEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_StartFallingEvent)
{
    prepareState(*this);
    triggerAndExpect<StartFallingEvent>({sut_->animationClipsNames_.disarmed.falling});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_GroundDetectionEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_HurtEvent)
{
    prepareState(*this);
    triggerAndExpect<HurtEvent>({sut_->animationClipsNames_.disarmed.posture.crouched.hurt});
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_AnimationPlayEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_ChangeAnimEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_StartDialogEvent)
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
TEST_F(CharacterControllerTests, IdleCrouchArmedChangeState_EndDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
