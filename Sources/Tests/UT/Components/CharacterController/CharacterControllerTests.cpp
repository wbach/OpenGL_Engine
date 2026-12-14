
#include "CharacterControllerTests.h"

#include <GameEngine/Components/Animation/JointPoseUpdater.h>
#include <GameEngine/Physics/IPhysicsApi.h>
#include <Logger/Log.h>
#include <Time/Time.h>

#include <algorithm>
#include <sstream>

#include "Components/Controllers/CharacterController/AnimationClipNames.h"
#include "GameEngine/Components/Animation/PoseUpdater.h"
#include "GameEngine/Components/Physics/SphereShape.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
namespace
{
std::string formatAnimations(const std::vector<std::string>& animations)
{
    std::ostringstream stream;
    stream << "[";

    for (std::size_t i = 0; i < animations.size(); ++i)
    {
        if (i > 0)
            stream << ", ";

        stream << animations[i];
    }

    stream << "]";
    return stream.str();
}

std::string formatVec3(const vec3& value)
{
    std::ostringstream stream;
    stream << "(" << value.x << ", " << value.y << ", " << value.z << ")";
    return stream.str();
}

std::string formatQuaternion(const Quaternion& value)
{
    std::ostringstream stream;
    stream << "(" << value.x << ", " << value.y << ", " << value.z << ", " << value.w << ")";
    return stream.str();
}
}  // namespace

MATCHER_P(CollisionDetectionActionMatcher, action, "Action matcher for CollisionDetection")
{
    return (arg.action == action);
}

CharacterControllerTests::CharacterControllerTests()
    : EngineBasedTest()
{
    LOG_DEBUG << "CharacterControllerTests::CharacterControllerTests";
}

CharacterControllerTests::~CharacterControllerTests()
{
    // EXPECT_CALL(*GetPhysicsApiMock(), RemoveShape(shapeId));
    // EXPECT_CALL(*GetPhysicsApiMock(), RemoveRigidBody(rigidbodyid));
    LOG_DEBUG << "";
}

// void CharacterControllerTests::SetUp()
// {
//     EXPECT_CALL(inputManagerMock, CalcualteMouseMove()).WillRepeatedly(Return(vec2i{0, 0}));

//     Update(ADVANCED_TIME_TRANSITION_TIME);  // To set first anim
// }

void CharacterControllerTests::SetUp()
{
    EngineBasedTest::SetUp();

    // PrepareScene();
    prepareSut();
    scene->Start();
    Update(Core::Time::Delta::zero());
    LOG_DEBUG << "Test case started.";
}

void CharacterControllerTests::TearDown()
{
}

void CharacterControllerTests::initAnimations()
{
    auto& clips  = sut_->animationClipsNames_;
    clips.equip  = {"equip"};
    clips.disarm = {"disarm"};

    clips.aim.idle   = "aimIdle";
    clips.aim.draw   = "drawArrow";
    clips.aim.recoil = "recoilArrow";

    clips.disarmed.dialog.listen                 = "DDL";
    clips.disarmed.dialog.say                    = "DDS";
    clips.disarmed.posture.crouched.idle         = "DCI";
    clips.disarmed.posture.crouched.death        = "DCD";
    clips.disarmed.posture.crouched.hurt         = "DCH";
    clips.disarmed.posture.crouched.rotate.left  = "DCRL";
    clips.disarmed.posture.crouched.rotate.right = "DCRR";

    clips.disarmed.posture.stand.idle         = "DI";
    clips.disarmed.posture.stand.death        = "DD";
    clips.disarmed.posture.stand.hurt         = "DH";
    clips.disarmed.posture.stand.rotate.left  = "DRL";
    clips.disarmed.posture.stand.rotate.right = "DRR";

    clips.disarmed.movement.run.forward  = "DRF";
    clips.disarmed.movement.run.backward = "DRB";
    clips.disarmed.movement.run.left     = "DMRL";
    clips.disarmed.movement.run.right    = "DMRR";

    clips.disarmed.movement.walk.forward  = "DWF";
    clips.disarmed.movement.walk.backward = "DWB";
    clips.disarmed.movement.walk.left     = "DMWL";
    clips.disarmed.movement.walk.right    = "DMWR";

    clips.disarmed.movement.crouch.forward  = "DCWF";
    clips.disarmed.movement.crouch.backward = "DCWB";
    clips.disarmed.movement.crouch.left     = "DCMRL";
    clips.disarmed.movement.crouch.right    = "DCMRR";

    clips.disarmed.sprint         = "DS";
    clips.disarmed.jump           = "DJ";
    clips.disarmed.falling        = "DF";
    clips.disarmed.dodgeDive      = "DDD";
    clips.disarmed.dodge.forward  = "DDF";
    clips.disarmed.dodge.backward = "DDB";
    clips.disarmed.dodge.left     = "DDL";
    clips.disarmed.dodge.right    = "DDR";

    clips.disarmed.attack = {
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"D1"}}}, .stateType = PlayStateType::idle},
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"D2"}}}, .stateType = PlayStateType::idle},
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"D3"}}}, .stateType = PlayStateType::idle}};

    disarmedAttackClip1 = &clips.disarmed.attack[0];
    disarmedAttackClip2 = &clips.disarmed.attack[1];
    disarmedAttackClip3 = &clips.disarmed.attack[2];

    clips.armed.dialog.listen                 = "ADL";
    clips.armed.dialog.say                    = "ADS";
    clips.armed.posture.crouched.idle         = "ACI";
    clips.armed.posture.crouched.death        = "ACD";
    clips.armed.posture.crouched.hurt         = "ACH";
    clips.armed.posture.crouched.rotate.left  = "ACRL";
    clips.armed.posture.crouched.rotate.right = "ACRR";

    clips.armed.posture.stand.idle         = "AI";
    clips.armed.posture.stand.death        = "AD";
    clips.armed.posture.stand.hurt         = "AH";
    clips.armed.posture.stand.rotate.left  = "ARL";
    clips.armed.posture.stand.rotate.right = "ARR";

    clips.armed.movement.run.forward  = "ARF";
    clips.armed.movement.run.backward = "ARB";
    clips.armed.movement.run.left     = "AMRL";
    clips.armed.movement.run.right    = "AMRR";

    clips.armed.movement.walk.forward  = "AWF";
    clips.armed.movement.walk.backward = "AWB";
    clips.armed.movement.walk.left     = "AMWL";
    clips.armed.movement.walk.right    = "AMWR";

    clips.armed.movement.crouch.forward  = "ACWF";
    clips.armed.movement.crouch.backward = "ACWB";
    clips.armed.movement.crouch.left     = "ACMRL";
    clips.armed.movement.crouch.right    = "ACMRR";

    clips.armed.sprint         = "AS";
    clips.armed.jump           = "AJ";
    clips.armed.falling        = "AF";
    clips.armed.dodgeDive      = "ADD";
    clips.armed.dodge.forward  = "ADF";
    clips.armed.dodge.backward = "ADB";
    clips.armed.dodge.left     = "ADL";
    clips.armed.dodge.right    = "ADR";

    clips.armed.attack = {
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"A1"}}}, .stateType = PlayStateType::idle},
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"A2"}}}, .stateType = PlayStateType::idle},
        AttackAnimation{.clipsSequence = {AnimSequence{.clipNames = {"A3"}}}, .stateType = PlayStateType::idle}};

    armedAttackClip1 = &clips.armed.attack[0];
    armedAttackClip2 = &clips.armed.attack[1];
    armedAttackClip3 = &clips.armed.attack[2];

    for (auto& clip : clips.equip.clipNames)
        addDummyClip(clip);

    for (auto& clip : clips.disarm.clipNames)
        addDummyClip(clip);

    addDummyClip(clips.aim.idle);
    addDummyClip(clips.aim.draw);
    addDummyClip(clips.aim.recoil);

    for (const auto& attackClip : clips.disarmed.attack)
    {
        for (auto& clipsSequene : attackClip.clipsSequence)
            addDummyClip(clipsSequene);
    }

    addDummyClip(clips.disarmed.jump);
    addDummyClip(clips.disarmed.falling);
    addDummyClip(clips.disarmed.sprint);
    addDummyClip(clips.disarmed.dodgeDive, AnimationClipInfo::PlayType::once, true);
    addDummyClip(clips.disarmed.dodge.forward);
    addDummyClip(clips.disarmed.dodge.backward);
    addDummyClip(clips.disarmed.dodge.left);
    addDummyClip(clips.disarmed.dodge.right);

    addDummyClip(clips.disarmed.dialog.listen);
    addDummyClip(clips.disarmed.dialog.say);
    addDummyClip(clips.disarmed.posture.crouched.death);
    addDummyClip(clips.disarmed.posture.crouched.idle);
    addDummyClip(clips.disarmed.posture.crouched.hurt);
    addDummyClip(clips.disarmed.posture.crouched.rotate.left);
    addDummyClip(clips.disarmed.posture.crouched.rotate.right);

    addDummyClip(clips.disarmed.posture.stand.death);
    addDummyClip(clips.disarmed.posture.stand.idle);
    addDummyClip(clips.disarmed.posture.stand.hurt);
    addDummyClip(clips.disarmed.posture.stand.rotate.left);
    addDummyClip(clips.disarmed.posture.stand.rotate.right);

    addDummyClip(clips.disarmed.movement.run.forward);
    addDummyClip(clips.disarmed.movement.run.backward);
    addDummyClip(clips.disarmed.movement.run.left);
    addDummyClip(clips.disarmed.movement.run.right);

    addDummyClip(clips.disarmed.movement.walk.forward);
    addDummyClip(clips.disarmed.movement.walk.backward);
    addDummyClip(clips.disarmed.movement.walk.left);
    addDummyClip(clips.disarmed.movement.walk.right);

    addDummyClip(clips.disarmed.movement.crouch.forward);
    addDummyClip(clips.disarmed.movement.crouch.backward);
    addDummyClip(clips.disarmed.movement.crouch.left);
    addDummyClip(clips.disarmed.movement.crouch.right);

    addDummyClip(clips.armed.dialog.listen);
    addDummyClip(clips.armed.dialog.say);

    addDummyClip(clips.armed.posture.crouched.death);
    addDummyClip(clips.armed.posture.crouched.idle);
    addDummyClip(clips.armed.posture.crouched.hurt);
    addDummyClip(clips.armed.posture.crouched.rotate.left);
    addDummyClip(clips.armed.posture.crouched.rotate.right);

    addDummyClip(clips.armed.posture.stand.death);
    addDummyClip(clips.armed.posture.stand.idle);
    addDummyClip(clips.armed.posture.stand.hurt);
    addDummyClip(clips.armed.posture.stand.rotate.left);
    addDummyClip(clips.armed.posture.stand.rotate.right);

    addDummyClip(clips.armed.movement.run.forward);
    addDummyClip(clips.armed.movement.run.backward);
    addDummyClip(clips.armed.movement.run.left);
    addDummyClip(clips.armed.movement.run.right);

    addDummyClip(clips.armed.movement.walk.forward);
    addDummyClip(clips.armed.movement.walk.backward);
    addDummyClip(clips.armed.movement.walk.left);
    addDummyClip(clips.armed.movement.walk.right);

    addDummyClip(clips.armed.movement.crouch.forward);
    addDummyClip(clips.armed.movement.crouch.backward);
    addDummyClip(clips.armed.movement.crouch.left);
    addDummyClip(clips.armed.movement.crouch.right);

    addDummyClip(clips.armed.jump);
    addDummyClip(clips.armed.sprint);
    addDummyClip(clips.armed.falling);
    addDummyClip(clips.armed.dodgeDive, AnimationClipInfo::PlayType::once, true);
    addDummyClip(clips.armed.dodge.forward);
    addDummyClip(clips.armed.dodge.backward);
    addDummyClip(clips.armed.dodge.left);
    addDummyClip(clips.armed.dodge.right);

    for (const auto& attackClip : clips.armed.attack)
    {
        for (auto& clipsSequene : attackClip.clipsSequence)
            addDummyClip(clipsSequene);
    }

    sut_->equipTimeStamp  = Core::Time::Sec(DUMMY_CLIP_LENGTH);
    sut_->disarmTimeStamp = Core::Time::Sec(DUMMY_CLIP_LENGTH);
}

void CharacterControllerTests::createDummySkeleton()
{
    sut_->lowerBodyGroupName = "lowerBody";
    sut_->upperBodyGroupName = "upperBody";

    animator_->jointGroups_.insert({sut_->lowerBodyGroupName, {"head", "neck", "leftHand", "rightHand"}});
    animator_->jointGroups_.insert({sut_->upperBodyGroupName, {"hips, leftLeg", "rightLeg"}});

    Animation::JointId id = 0;
    Animation::Joint rootJoint;
    rootJoint.name = "Armature";
    rootJoint.id   = id;

    for (const auto& [_, group] : animator_->jointGroups_)
    {
        for (const auto& jointName : group)
        {
            Animation::Joint joint;
            joint.name = jointName;
            joint.id   = ++id;
            rootJoint.addChild(joint);
        }
    }

    model_->setSkeletonRootJoint(std::move(rootJoint));
}

void CharacterControllerTests::addDummyClip(const std::string& name, AnimationClipInfo::PlayType playType, bool rootMontion)
{
    Animation::AnimationClip clip(name);

    for (int i = 0; i <= DUMMY_FRAMES; ++i)
    {
        clip.AddFrame(
            Animation::KeyFrame{{Core::Time::Sec(DUMMY_FRAME_TIME_DELTA) * (float)i}, {{0, Animation::JointTransform{}}}});
    }

    LOG_DEBUG << "addDummyClip: " << name << " Length: " << clip.GetLength();
    animator_->AddAnimationClip(name, clip, playType, rootMontion);
}

void CharacterControllerTests::Update(Core::Time::Delta deltaTime)
{
    const auto stateBeforeUpdate = sut_->getCurrentStateName();

    SCOPED_TRACE(
        "CharacterController Update:"
        "\nDelta time: " +
        std::to_string(deltaTime.count()) + "\nState before update: " + stateBeforeUpdate);

    LOG_DEBUG << "Update deltaTime: " << deltaTime.count();
    LOG_DEBUG << "State before update: " << stateBeforeUpdate;

    scene->FullUpdate(deltaTime);

    LOG_DEBUG << "State after update: " << sut_->getCurrentStateName();
}

void CharacterControllerTests::expectAnyRotation()
{
    SCOPED_TRACE("Expected at least one SetRotation call.");

    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(AtLeast(1));

    rotationIsExpected = true;
}

void CharacterControllerTests::expectAnimsToBeSet(const std::vector<std::string>& expected)
{
    const auto& actual = animator_->getCurrentAnimationName();

    auto sortedExpected = expected;
    auto sortedActual   = actual;

    std::sort(sortedExpected.begin(), sortedExpected.end());
    std::sort(sortedActual.begin(), sortedActual.end());

    EXPECT_EQ(sortedActual, sortedExpected) << "\nExpected animations: " << formatAnimations(expected)
                                            << "\nActual animations:   " << formatAnimations(actual);
}

void CharacterControllerTests::expectNoMove()
{
    SCOPED_TRACE("Expected no SetVelocityRigidbody calls.");

    EXPECT_CALL(*GetPhysicsApiMock(), SetVelocityRigidbody(rigidbodyid, _)).Times(0);
}

void CharacterControllerTests::expectNoRotation()
{
    SCOPED_TRACE("Expected no SetRotation calls.");

    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(_))).Times(0);
    rotationIsExpected = false;
}

void CharacterControllerTests::expectVelocity(const vec3& dir, const vec3& moveSpeed, const vec3& currentVelocity)
{
    const auto normalizedDir = glm::normalize(dir);
    const auto velocity      = normalizedDir * glm::length(moveSpeed * normalizedDir);

    SCOPED_TRACE(
        "Velocity expectation:"
        "\nDirection: " +
        formatVec3(dir) + "\nMove speed: " + formatVec3(moveSpeed) + "\nExpected velocity: " + formatVec3(velocity) +
        "\nCurrent velocity: " + formatVec3(currentVelocity));

    LOG_DEBUG << "Expected dir: " << dir;
    LOG_DEBUG << "Expected speed: " << moveSpeed;
    LOG_DEBUG << "Expected velocity: " << velocity;

    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));

    EXPECT_CALL(*GetPhysicsApiMock(), GetVelocity(rigidbodyid)).WillRepeatedly(Return(currentVelocity));

    EXPECT_CALL(*GetPhysicsApiMock(), SetVelocityRigidbody(rigidbodyid, velocity))
        .Times(AtLeast(1))
        .WillRepeatedly(SaveArg<1>(&lastSetVelocity));

    velocityIsExpected = true;
}

void CharacterControllerTests::expectForwardVelocity(float speed)
{
    const vec3 expectedVelocity{0.f, 0.f, speed};

    SCOPED_TRACE(
        "Forward velocity expectation:"
        "\nExpected speed: " +
        std::to_string(speed) + "\nExpected velocity: " + formatVec3(expectedVelocity));

    LOG_DEBUG << "Expected speed: " << speed;

    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));

    EXPECT_CALL(*GetPhysicsApiMock(), GetVelocity(rigidbodyid)).WillRepeatedly(Return(vec3(0)));

    EXPECT_CALL(*GetPhysicsApiMock(), SetVelocityRigidbody(rigidbodyid, expectedVelocity))
        .Times(AtLeast(1))
        .WillRepeatedly(SaveArg<1>(&lastSetVelocity));

    velocityIsExpected = true;
}

void CharacterControllerTests::expectLeftVelocity(float speed)
{
    const vec3 expectedVelocity{speed, 0.f, 0.f};

    SCOPED_TRACE(
        "Left velocity expectation:"
        "\nExpected speed: " +
        std::to_string(speed) + "\nExpected velocity: " + formatVec3(expectedVelocity));

    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));

    EXPECT_CALL(*GetPhysicsApiMock(), GetVelocity(rigidbodyid)).WillRepeatedly(Return(vec3(0)));

    EXPECT_CALL(*GetPhysicsApiMock(), SetVelocityRigidbody(rigidbodyid, expectedVelocity))
        .Times(AtLeast(1))
        .WillRepeatedly(SaveArg<1>(&lastSetVelocity));

    velocityIsExpected = true;
}

Rotation CharacterControllerTests::createRotaion(float rotateSpeed, Core::Time::Delta deltaTime)
{
    const float yaw = glm::radians(rotateSpeed * Core::Time::Sec(deltaTime));
    return glm::angleAxis(yaw, glm::vec3(0.f, 1.f, 0.f));
}

void CharacterControllerTests::expectRotatation(Core::Time::Delta deltaTime, float rotateSpeed)
{
    const auto rotation = createRotaion(rotateSpeed, deltaTime);

    SCOPED_TRACE(
        "Rotation expectation:"
        "\nDelta time: " +
        std::to_string(deltaTime.count()) + "\nRotate speed: " + std::to_string(rotateSpeed) +
        "\nExpected quaternion: " + formatQuaternion(rotation.value_));

    LOG_DEBUG << "Expected rotation: " << rotation.value_;

    EXPECT_CALL(*GetPhysicsApiMock(), GetRotation(rigidbodyid)).WillRepeatedly(Return(Rotation().value_));

    EXPECT_CALL(*GetPhysicsApiMock(), SetRotation(rigidbodyid, Matcher<const Quaternion&>(rotation.value_))).Times(AtLeast(1));

    rotationIsExpected = true;
}

void CharacterControllerTests::expectRotationLeft(Core::Time::Delta dt)
{
    expectRotatation(dt, DEFAULT_TURN_SPEED);
}

void CharacterControllerTests::expectRotationRight(Core::Time::Delta dt)
{
    expectRotatation(dt, -DEFAULT_TURN_SPEED);
}

void CharacterControllerTests::expectRotationLeft(float dt)
{
    expectRotatation(Core::Time::Sec(dt), DEFAULT_TURN_SPEED);
}

void CharacterControllerTests::expectRotationRight(float dt)
{
    expectRotatation(Core::Time::Sec(dt), -DEFAULT_TURN_SPEED);
}

void CharacterControllerTests::expectRootboneRotation(const vec3& dir)
{
    Update(Core::Time::Sec(DEFAULT_MOVING_CHANGE_DIR_SPEED));

    const auto currentBoneRotation = glm::quat_cast(animator_->masterSkeletonData.skeleton.getRotation());

    const auto expectedBoneRotation =
        glm::angleAxis(glm::orientedAngle(VECTOR_FORWARD, glm::normalize(dir), VECTOR_UP), VECTOR_UP);

    SCOPED_TRACE(
        "Root bone rotation:"
        "\nDirection: " +
        formatVec3(dir) + "\nExpected quaternion: " + formatQuaternion(expectedBoneRotation) +
        "\nActual quaternion: " + formatQuaternion(currentBoneRotation) +
        "\nExpected Euler: " + formatVec3(Rotation(expectedBoneRotation).GetEulerDegrees().value) +
        "\nActual Euler: " + formatVec3(Rotation(currentBoneRotation).GetEulerDegrees().value));

    LOG_DEBUG << "Expected bone rotation: " << expectedBoneRotation
              << ", Euler: " << Rotation(expectedBoneRotation).GetEulerDegrees().value;

    LOG_DEBUG << "Current bone rotation: " << currentBoneRotation
              << ", Euler: " << Rotation(currentBoneRotation).GetEulerDegrees().value;

    constexpr auto epsilon = std::numeric_limits<float>::epsilon();

    EXPECT_NEAR(currentBoneRotation.x, expectedBoneRotation.x, epsilon);
    EXPECT_NEAR(currentBoneRotation.y, expectedBoneRotation.y, epsilon);
    EXPECT_NEAR(currentBoneRotation.z, expectedBoneRotation.z, epsilon);
    EXPECT_NEAR(currentBoneRotation.w, expectedBoneRotation.w, epsilon);
}
void CharacterControllerTests::prepareSut()
{
    model_          = std::make_unique<Model>(*graphicsApi);
    auto gameObject = scene->CreateGameObject("Test GameObject");
    EXPECT_CALL(*GetPhysicsApiMock(), SetAngularFactor(_, Matcher<float>(_))).Times(AtLeast(1));
    EXPECT_CALL(*GetPhysicsApiMock(), CreateSphereColider(_, _, _)).WillOnce(Return(shapeId));
    EXPECT_CALL(*GetPhysicsApiMock(), CreateRigidbody(shapeId, _, _, _, _, _)).WillOnce(Return(rigidbodyid));

    EXPECT_CALL(*GetPhysicsApiMock(),
                setCollisionCallback(_, CollisionDetectionActionMatcher(GameEngine::Physics::CollisionDetection::Action::onExit)))
        .WillRepeatedly(DoAll(SaveArg<1>(&groundExitSub.second), Return(groundExitSub.first)));

    EXPECT_CALL(
        *GetPhysicsApiMock(),
        setCollisionCallback(_, CollisionDetectionActionMatcher(GameEngine::Physics::CollisionDetection::Action::onEnter)))
        .WillRepeatedly(DoAll(SaveArg<1>(&groundEnterSub.second), Return(groundEnterSub.first)));

    sut_       = &gameObject->AddComponent<CharacterController>();
    animator_  = &gameObject->AddComponent<Animator>();
    rigidbody_ = &gameObject->AddComponent<Rigidbody>();

    gameObject->AddComponent<RendererComponent>().AddModel(model_.get());
    gameObject->AddComponent<SphereShape>();

    createDummySkeleton();
    initAnimations();

    auto weaponPtr = scene->CreateGameObject("WeaponObjName");
    weaponPtr->AddComponent<PoseUpdater>();
    scene->AddGameObject(std::move(weaponPtr), gameObject.get());
    scene->AddGameObject(std::move(gameObject));
    scene->FullUpdate(Core::Time::Delta::zero());
}
