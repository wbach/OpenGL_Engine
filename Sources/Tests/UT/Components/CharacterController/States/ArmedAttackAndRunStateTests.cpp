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

    test.triggerAndExpect<AttackEvent>({test.sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                        test.sut_->animationClipsNames_.armed.movement.run.forward});
}
}  // namespace

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_CrouchChangeStateEvent)
{
    prepareState(*this);
    // queue DrawArrowEvent
    triggerAndExpect<CrouchChangeStateEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                              sut_->animationClipsNames_.armed.movement.run.forward});

    // wait until attack finish
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.crouch.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DrawArrowEvent)
{
    prepareState(*this);
    // queue DrawArrowEvent
    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front(),
                                      sut_->animationClipsNames_.armed.movement.run.forward});

    // wait until attack finish
    Update(ADVANCED_TIME_CLIP_TIME);
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.walk.forward, sut_->animationClipsNames_.aim.draw});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveForwardEvent)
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
    expectNoMove();
    triggerAndExpect<MoveForwardEvent>({attackClipName});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveBackwardEvent)
{
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    prepareState(*this);
    expectNoMove();
    triggerAndExpect<MoveBackwardEvent>({attackClipName});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveLeftEvent_EndMoveLeftEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    expectVelocity(VECTOR_FORWARD + VECTOR_LEFT, vec3(DEFAULT_RUN_SPEED, 0.0, DEFAULT_RUN_SPEED));
    triggerAndExpect<MoveLeftEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                    {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_FORWARD + VECTOR_LEFT);
    expectVelocity(VECTOR_LEFT, vec3(DEFAULT_RUN_SPEED, 0.0, 0.0));
    triggerAndExpect<EndForwardMoveEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                          {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_LEFT);
    triggerAndExpect<EndMoveLeftEvent>({attackClipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveRightEvent_EndMoveRightEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();

    expectVelocity(VECTOR_FORWARD + VECTOR_RIGHT, vec3(DEFAULT_RUN_SPEED, 0.0, DEFAULT_RUN_SPEED));
    triggerAndExpect<MoveRightEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                     {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_FORWARD + VECTOR_RIGHT);
    expectVelocity(VECTOR_RIGHT, vec3(DEFAULT_RUN_SPEED, 0.0, 0.0));
    triggerAndExpect<EndForwardMoveEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                          {Core::Time::Delta::zero()});
    expectRootboneRotation(VECTOR_RIGHT);
    triggerAndExpect<EndMoveRightEvent>({attackClipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DeathEvent)
{
    prepareState(*this);
    triggerAndExpect<DeathEvent>({sut_->animationClipsNames_.armed.posture.stand.death});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_WalkChangeStateEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<WalkChangeStateEvent>({attackClipName, sut_->animationClipsNames_.armed.movement.walk.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_WeaponStateEvent)
{
    prepareState(*this);
    const auto& attackClipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<WeaponStateEvent>({sut_->animationClipsNames_.armed.movement.run.forward, attackClipName});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.run.forward, sut_->animationClipsNames_.disarm.front()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EndForwardMoveEvent)
{
    prepareState(*this);
    const auto& clip = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectNoMove();
    triggerAndExpect<EndForwardMoveEvent>({clip});
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.posture.stand.idle});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EndBackwardMoveEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectNoMove();
    triggerAndExpect<MoveBackwardEvent>({clipName}, {Core::Time::Delta::zero()});
    expectForwardVelocity(DEFAULT_RUN_SPEED);
    triggerAndExpect<EndBackwardMoveEvent>({clipName, sut_->animationClipsNames_.armed.movement.run.forward},
                                           {Core::Time::Delta::zero()});
    triggerAndExpect<EndForwardMoveEvent>({clipName}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_RotateLeftEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectRotationLeft();
    triggerAndExpect<RotateLeftEvent>({clipName, sut_->animationClipsNames_.armed.movement.run.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_RotateRightEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    expectRotationRight();
    triggerAndExpect<RotateRightEvent>({clipName, sut_->animationClipsNames_.armed.movement.run.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_RotateTargetEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    auto targetRotation = createRotaion(DEFAULT_TURN_SPEED, ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<RotateTargetEvent>(RotateTargetEvent{targetRotation.value_},
                                        {clipName, sut_->animationClipsNames_.armed.movement.run.forward});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_SprintStateChangeEvent)
{
    prepareState(*this);
    const auto& clipName = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    triggerAndExpect<SprintStateChangeEvent>({clipName, sut_->animationClipsNames_.armed.movement.run.forward});

    expectForwardVelocity(DEFAULT_SPRINT_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.armed.sprint});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_AttackEvent)
{
    prepareState(*this);
    const auto& clip1                                    = sut_->animationClipsNames_.armed.attack[0].clipsSequence.front();
    auto& clip2                                          = sut_->animationClipsNames_.armed.attack[1].clipsSequence.front();
    const auto& clip3                                    = sut_->animationClipsNames_.armed.attack[2].clipsSequence.front();
    sut_->animationClipsNames_.armed.attack[1].stateType = GameEngine::Components::PlayStateType::idle;

    triggerAndExpect<AttackEvent>({clip1, sut_->animationClipsNames_.armed.movement.run.forward});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<AttackEvent>({clip2});

    Update(ADVANCED_TIME_CLIP_TIME);
    ;
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({clip3, sut_->animationClipsNames_.armed.movement.run.forward});

    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.run.forward});
}
TEST_F(CharacterControllerTests, ArmedAttackAndRunState_AttackEventWhenRunBackwardAnimOnly)
{
    EXPECT_CALL(*GetPhysicsApiMock(), GetVelocity(rigidbodyid)).WillRepeatedly(Return(vec3(0)));
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    expectForwardVelocity(-DEFAULT_RUN_SPEED);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});

    triggerAndExpect<WeaponStateEvent>({sut_->animationClipsNames_.armed.posture.stand.idle},
                                       {ADVANCED_TIME_TRANSITION_TIME, ADVANCED_TIME_CLIP_TIME, ADVANCED_TIME_TRANSITION_TIME});

    triggerAndExpect<MoveBackwardEvent>({sut_->animationClipsNames_.armed.movement.run.forward});

    expectNoMove();
    triggerAndExpect<AttackEvent>({sut_->animationClipsNames_.armed.attack.front().clipsSequence.front()});
    expectForwardVelocity(-DEFAULT_RUN_SPEED);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.movement.run.forward});
}
TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveForwardAndLeftEvent)
{
    const auto& clip = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    prepareState(*this);
    expectVelocity(VECTOR_FORWARD + VECTOR_LEFT, vec3(DEFAULT_RUN_SPEED, 0.0, DEFAULT_RUN_SPEED));
    triggerAndExpect<MoveLeftEvent>({clip, sut_->animationClipsNames_.armed.movement.run.forward});
    expectVelocity(VECTOR_LEFT, vec3(DEFAULT_RUN_SPEED, 0.0, 0.0));
    triggerAndExpect<EndForwardMoveEvent>({clip, sut_->animationClipsNames_.armed.movement.run.forward},
                                          {Core::Time::Delta::zero()});
    triggerAndExpect<EndMoveLeftEvent>({clip}, {Core::Time::Delta::zero()});
}
TEST_F(CharacterControllerTests, ArmedAttackAndRunState_PR_MoveStopAndGoDuringAttack)
{
    for (auto& state : sut_->animationClipsNames_.armed.attack)
    {
        state.stateType = GameEngine::Components::PlayStateType::run;
    }
    const auto& attackClip = sut_->animationClipsNames_.armed.attack.front().clipsSequence.front();
    prepareState(*this);
    triggerAndExpect<EndForwardMoveEvent>({attackClip}, {Core::Time::Delta::zero()});
    triggerAndExpect<MoveForwardEvent>({attackClip, sut_->animationClipsNames_.armed.movement.run.forward},
                                       {Core::Time::Delta::zero()});
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    triggerAndExpect<EndForwardMoveEvent>({sut_->animationClipsNames_.armed.posture.stand.idle}, {Core::Time::Delta::zero()});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_MoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EndRotationEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_JumpEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_JumpConfirmEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeDiveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeForwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeBackwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DodgeEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EquipEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_DisarmEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_ReloadArrowEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_AimStartEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_AimStopEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_StartFallingEvent)
{
    prepareState(*this);
    triggerAndExpect<StartFallingEvent>({sut_->animationClipsNames_.armed.falling});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_GroundDetectionEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_HurtEvent)
{
    prepareState(*this);
    triggerAndExpect<HurtEvent>({sut_->animationClipsNames_.armed.posture.stand.hurt});
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_AnimationPlayEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_ChangeAnimEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_StartDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EndDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, ArmedAttackAndRunState_EndAttackEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
