#include "../CharacterControllerTests.h"

namespace
{
void prepareState(CharacterControllerTests& test)
{
    for (auto& state : test.sut_->animationClipsNames_.armed.attack)
    {
        state.stateType = GameEngine::Components::PlayStateType::run;
    }

    EXPECT_CALL(*test.GetPhysicsApiMock(), GetVelocity(test.rigidbodyid)).WillRepeatedly(Return(vec3(0)));
    EXPECT_CALL(*test.GetPhysicsApiMock(), GetRotation(test.rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    test.expectForwardVelocity(DEFAULT_RUN_SPEED);

    test.expectAnimsToBeSet({test.sut_->animationClipsNames_.disarmed.posture.stand.idle});
    test.triggerAndExpect<WeaponStateEvent>(
        {test.sut_->animationClipsNames_.armed.posture.stand.idle},
        {ADVANCED_TIME_TRANSITION_TIME, ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});

    test.triggerAndExpect<MoveForwardEvent>({test.sut_->animationClipsNames_.armed.movement.run.forward});
    test.expectForwardVelocity(DEFAULT_WALK_SPEED);
    test.triggerAndExpect<WalkChangeStateEvent>({test.sut_->animationClipsNames_.armed.movement.walk.forward});

    test.triggerAndExpect<AttackEvent>({test.sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                        test.sut_->animationClipsNames_.armed.movement.walk.forward});
}
}  // namespace

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_CrouchChangeStateEvent)
{
    prepareState(*this);
    // queue DrawArrowEvent
    triggerAndExpect<CrouchChangeStateEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                              sut_->animationClipsNames_.armed.movement.walk.forward});

    // wait until attack finish
    Update(ADVANCED_TIME_CLIP_TIME);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.crouch.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DrawArrowEvent)
{
    prepareState(*this);
    // queue DrawArrowEvent
    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                      sut_->animationClipsNames_.armed.movement.walk.forward});

    // wait until attack finish
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.walk.forward, sut_->animationClipsNames_.aim.draw});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveForwardEvent)
{
    prepareState(*this);

    for (auto& state : sut_->animationClipsNames_.armed.attack)
    {
        state.stateType = GameEngine::Components::PlayStateType::run;
    }

    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    triggerAndExpect<EndForwardMoveEvent>({attackClipName});

    expectForwardVelocity(-DEFAULT_RUN_SPEED);
    triggerAndExpect<MoveBackwardEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                        {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_BACKWARD);
    expectForwardVelocity(-DEFAULT_WALK_SPEED);
    triggerAndExpect<WalkChangeStateEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward});

    expectNoMove();
    triggerAndExpect<MoveForwardEvent>({attackClipName});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveBackwardEvent)
{
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    prepareState(*this);
    expectNoMove();
    triggerAndExpect<MoveBackwardEvent>({attackClipName});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveLeftEvent_EndMoveLeftEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    expectVelocity(VECTOR_FORWARD + VECTOR_LEFT, vec3(DEFAULT_WALK_SPEED, 0.0, DEFAULT_WALK_SPEED));
    triggerAndExpect<MoveLeftEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward},
                                    {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_FORWARD + VECTOR_LEFT);
    expectVelocity(VECTOR_LEFT, vec3(DEFAULT_WALK_SPEED, 0.0, 0.0));
    triggerAndExpect<EndForwardMoveEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward},
                                          {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_LEFT);
    triggerAndExpect<EndMoveLeftEvent>({attackClipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveRightEvent_EndMoveRightEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    expectVelocity(VECTOR_FORWARD + VECTOR_RIGHT, vec3(DEFAULT_WALK_SPEED, 0.0, DEFAULT_WALK_SPEED));
    triggerAndExpect<MoveRightEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward},
                                     {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_FORWARD + VECTOR_RIGHT);
    expectVelocity(VECTOR_RIGHT, vec3(DEFAULT_WALK_SPEED, 0.0, 0.0));
    triggerAndExpect<EndForwardMoveEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward},
                                          {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_RIGHT);
    triggerAndExpect<EndMoveRightEvent>({attackClipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DeathEvent)
{
    prepareState(*this);
    triggerAndExpect<DeathEvent>({sut_->animationClipsNames_.armed.posture.stand.death});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_WalkChangeStateEvent)
{
    prepareState(*this);
    expectForwardVelocity(DEFAULT_RUN_SPEED);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    triggerAndExpect<WalkChangeStateEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_WeaponStateEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<WeaponStateEvent>({sut_->animationClipsNames_.armed.movement.walk.forward, attackClipName});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.walk.forward, sut_->animationClipsNames_.disarm.front()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndForwardMoveEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<EndForwardMoveEvent>({attackClipName});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndBackwardMoveEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectNoMove();
    triggerAndExpect<MoveBackwardEvent>({clipName}, {Core::Time::Delta::zero()});
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<EndBackwardMoveEvent>({clipName, sut_->animationClipsNames_.armed.movement.walk.forward},
                                           {Core::Time::Delta::zero()});
    triggerAndExpect<EndForwardMoveEvent>({clipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_RotateLeftEvent)
{
    prepareState(*this);
    expectRotationLeft();
    triggerAndExpect<RotateLeftEvent>(
        {armedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.armed.movement.walk.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_RotateRightEvent)
{
    prepareState(*this);
    expectRotationRight();
    triggerAndExpect<RotateRightEvent>(
        {armedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.armed.movement.walk.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_RotateTargetEvent)
{
    prepareState(*this);
    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    auto targetRotation = createRotaion(DEFAULT_TURN_SPEED, ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<RotateTargetEvent>(
        RotateTargetEvent{targetRotation.value_},
        {armedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.armed.movement.walk.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_SprintStateChangeEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<SprintStateChangeEvent>({clipName, sut_->animationClipsNames_.armed.movement.walk.forward});

    expectForwardVelocity(DEFAULT_SPRINT_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.sprint});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_AttackEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<AttackEvent>({clipName, sut_->animationClipsNames_.armed.movement.walk.forward});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.attack[1].clipsSequence.front(),
                        sut_->animationClipsNames_.armed.movement.walk.forward});
}
TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_AttackEventWhenWalkBackward)
{
    EXPECT_CALL(*GetPhysicsApiMock(), GetVelocity(rigidbodyid)).WillRepeatedly(Return(vec3(0)));
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    expectForwardVelocity(-DEFAULT_RUN_SPEED);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    triggerAndExpect<WeaponStateEvent>({sut_->animationClipsNames_.armed.posture.stand.idle},
                                       {ADVANCED_TIME_TRANSITION_TIME, ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});

    triggerAndExpect<MoveBackwardEvent>({sut_->animationClipsNames_.armed.movement.run.forward});
    expectForwardVelocity(-DEFAULT_WALK_SPEED);
    triggerAndExpect<WalkChangeStateEvent>({sut_->animationClipsNames_.armed.movement.walk.forward});

    expectNoMove();
    triggerAndExpect<AttackEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front()});
    expectForwardVelocity(-DEFAULT_WALK_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.walk.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_MoveRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndMoveLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndMoveRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndRotationEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_JumpEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_JumpConfirmEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeDiveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeForwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeBackwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DodgeEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndAttackEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EquipEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_DisarmEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_ReloadArrowEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_AimStartEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_AimStopEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_StartFallingEvent)
{
    prepareState(*this);
    triggerAndExpect<StartFallingEvent>({sut_->animationClipsNames_.armed.falling});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_GroundDetectionEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_HurtEvent)
{
    prepareState(*this);
    triggerAndExpect<HurtEvent>({sut_->animationClipsNames_.armed.posture.stand.hurt});
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_AnimationPlayEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_ChangeAnimEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_StartDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndWalkState_EndDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
