#include "../CharacterControllerTests.h"

namespace
{
void prepareState(CharacterControllerTests& test)
{
    test.expectAnimsToBeSet({test.sut_->animationClipsNames_.disarmed.posture.stand.idle});
    test.triggerAndExpect<AttackEvent>({test.sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front()},
                                       {ADVANCED_TIME_TRANSITION_TIME});
}
}  // namespace

TEST_F(CharacterControllerTests, DisarmedAttackState_CrouchChangeStateEvent)
{
    prepareState(*this);

    triggerAndExpect<CrouchChangeStateEvent>({sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front()},
                                             {ADVANCED_TIME_TRANSITION_TIME});
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.crouched.idle});
}
TEST_F(CharacterControllerTests, DisarmedAttackState_DrawArrowEvent)
{
    prepareState(*this);

    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.equip.front()}, {ADVANCED_TIME_TRANSITION_TIME});
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.aim.draw});
}
TEST_F(CharacterControllerTests, DisarmedAttackState_AimStopDuringDrawArrowEvent)
{
    prepareState(*this);
    triggerAndExpect<DrawArrowEvent>({sut_->animationClipsNames_.equip.front()}, {ADVANCED_TIME_TRANSITION_TIME});

    triggerAndExpect<AimStopEvent>({sut_->animationClipsNames_.equip.front()});
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.armed.posture.stand.idle});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_WeaponStateEvent)
{
    prepareState(*this);

    triggerAndExpect<WeaponStateEvent>({sut_->animationClipsNames_.equip.front()}, {ADVANCED_TIME_TRANSITION_TIME});
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DeathEvent)
{
    prepareState(*this);

    triggerAndExpect<DeathEvent>({sut_->animationClipsNames_.disarmed.posture.stand.death});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveForwardEvent_idle)
{
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    triggerAndExpect<AttackEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<MoveForwardEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});

    expectNoMove();
    expectAnimsToBeSet({clip});

    expectForwardVelocity(DEFAULT_RUN_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.run.forward});
    expectRootboneRotation(VECTOR_FORWARD);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveForwardEvent_walk)
{
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    sut_->animationClipsNames_.disarmed.attack.front().stateType = GameEngine::Components::PlayStateType::walk;
    triggerAndExpect<AttackEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});

    expectForwardVelocity(DEFAULT_WALK_SPEED);
    triggerAndExpect<MoveForwardEvent>({sut_->animationClipsNames_.disarmed.movement.walk.forward, clip});
    expectRootboneRotation(VECTOR_FORWARD);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveForwardEvent_run)
{
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    sut_->animationClipsNames_.disarmed.attack.front().stateType = GameEngine::Components::PlayStateType::run;
    triggerAndExpect<AttackEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});

    expectForwardVelocity(DEFAULT_RUN_SPEED);
    triggerAndExpect<MoveForwardEvent>({sut_->animationClipsNames_.disarmed.movement.run.forward, clip});
    expectRootboneRotation(VECTOR_FORWARD);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveForwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_RunBackwardEvent_idle)
{
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    triggerAndExpect<AttackEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<MoveBackwardEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});

    expectNoMove();
    expectAnimsToBeSet({clip});

    expectForwardVelocity(-DEFAULT_RUN_SPEED);
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.run.forward});
    expectRootboneRotation(VECTOR_BACKWARD);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveLeftEvent_idle)
{
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    triggerAndExpect<AttackEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<MoveLeftEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});
    expectNoMove();
    expectAnimsToBeSet({clip});

    expectVelocity(VECTOR_LEFT, vec3(DEFAULT_RUN_SPEED, 0.0, 0));
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.run.forward});
    expectRootboneRotation(VECTOR_LEFT);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveRightEvent_idle)
{
    auto& clip = sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front();
    ;
    triggerAndExpect<AttackEvent>({sut_->animationClipsNames_.disarmed.attack.front().clipsSequence.front()},
                                  {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<MoveRightEvent>({clip}, {ADVANCED_TIME_TRANSITION_TIME});
    expectNoMove();
    expectAnimsToBeSet({clip});

    expectVelocity(VECTOR_RIGHT, vec3(DEFAULT_RUN_SPEED, 0.0, 0));
    Update(ADVANCED_TIME_CLIP_TIME);
    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);

    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.movement.run.forward});
    expectRootboneRotation(VECTOR_RIGHT);
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_RotateLeftEvent)
{
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    triggerAndExpect<AttackEvent>({disarmedAttackClip1->clipsSequence.front()}, {ADVANCED_TIME_TRANSITION_TIME});

    expectRotationLeft();
    triggerAndExpect<RotateLeftEvent>(
        {disarmedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.disarmed.posture.stand.rotate.left});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_RotateRightEvent)
{
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    triggerAndExpect<AttackEvent>({disarmedAttackClip1->clipsSequence.front()}, {ADVANCED_TIME_TRANSITION_TIME});

    expectRotationRight();
    triggerAndExpect<RotateRightEvent>(
        {disarmedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.disarmed.posture.stand.rotate.right});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_RotateTargetEvent)
{
    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    triggerAndExpect<AttackEvent>({disarmedAttackClip1->clipsSequence.front()}, {ADVANCED_TIME_TRANSITION_TIME});

    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    auto targetRotation = createRotaion(DEFAULT_TURN_SPEED, ADVANCED_TIME_TRANSITION_TIME);
    triggerAndExpect<RotateTargetEvent>(
        RotateTargetEvent{targetRotation.value_},
        {disarmedAttackClip1->clipsSequence.front(), sut_->animationClipsNames_.disarmed.posture.stand.rotate.right});
}
TEST_F(CharacterControllerTests, DisarmedAttackState_EndAttackEvent)
{
    prepareState(*this);
    triggerAndExpect<EndAttackEvent>({sut_->animationClipsNames_.disarmed.posture.stand.idle}, {ADVANCED_TIME_TRANSITION_TIME});
}
TEST_F(CharacterControllerTests, DisarmedAttackState_AttackEvent)
{
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
    const auto& clip1                                       = sut_->animationClipsNames_.disarmed.attack[0].clipsSequence.front();
    const auto& clip3                                       = sut_->animationClipsNames_.disarmed.attack[2].clipsSequence.front();
    auto& clip2                                             = sut_->animationClipsNames_.disarmed.attack[1].clipsSequence.front();
    sut_->animationClipsNames_.disarmed.attack[1].stateType = GameEngine::Components::PlayStateType::run;

    triggerAndExpect<AttackEvent>({clip1}, {ADVANCED_TIME_TRANSITION_TIME});
    triggerAndExpect<AttackEvent>({clip1}, {Core::Time::Delta::zero()});

    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    triggerAndExpect<AttackEvent>({clip2}, {Core::Time::Delta::zero()});

    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);

    triggerAndExpect<AttackEvent>({clip3}, {Core::Time::Delta::zero()});

    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    expectAnimsToBeSet({clip1});

    Update(ADVANCED_TIME_TRANSITION_TIME);
    Update(ADVANCED_TIME_CLIP_TIME);
    expectAnimsToBeSet({sut_->animationClipsNames_.disarmed.posture.stand.idle});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_MoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_WalkChangeStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_SprintStateChangeEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndForwardMoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndBackwardMoveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndMoveLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndMoveRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndRotationEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_JumpEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_JumpConfirmEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeDiveEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeForwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeBackwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeLeftEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeRightEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DodgeEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EquipEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_DisarmEndStateEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_ReloadArrowEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_AimStartEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_AimStopEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_StartFallingEvent)
{
    prepareState(*this);
    triggerAndExpect<StartFallingEvent>({sut_->animationClipsNames_.disarmed.falling});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_GroundDetectionEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_HurtEvent)
{
    prepareState(*this);
    triggerAndExpect<HurtEvent>({sut_->animationClipsNames_.disarmed.posture.stand.hurt});
}

TEST_F(CharacterControllerTests, DisarmedAttackState_AnimationPlayEndEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_ChangeAnimEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_StartDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}

TEST_F(CharacterControllerTests, DisarmedAttackState_EndDialogEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
TEST_F(CharacterControllerTests, DisarmedAttackState_MoveBackwardEvent)
{
    prepareState(*this);
    /* TODO: Implement test */
}
