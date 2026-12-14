#pragma once
#include <Core/Time/Time.h>
#include <Core/Time/Timer.h>
#include <Logger/Log.h>
#include <Utils/Utils.h>
#include <gtest/gtest.h>

#include "Components/Controllers/CharacterController/AnimationClipNames.h"
#include "GameEngine/Components/Animation/Animator.h"
#include "GameEngine/Components/Animation/Context.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/MoveSpeed.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "Tests/UT/EngineBasedTest.h"

using namespace GameEngine;
using namespace GameEngine::Components;
using namespace ::testing;

inline const int DUMMY_FRAMES                         = 4;
inline const Core::Time::Delta DUMMY_FRAME_TIME_DELTA = ::Core::Time::Ms(250);
inline const Core::Time::Delta DUMMY_CLIP_LENGTH      = DUMMY_FRAME_TIME_DELTA * DUMMY_FRAMES;
inline const Core::Time::Delta ADVANCED_TIME_TRANSITION_TIME =
    Core::Time::Sec(DEFAULT_ANIMATION_TRANSITION_TIME) + Core::Time::Ms(100);
inline const Core::Time::Delta ADVANCED_TIME_CLIP_TIME = DUMMY_CLIP_LENGTH + Core::Time::Ms(100);

struct CharacterControllerTests : public EngineBasedTest
{
    CharacterControllerTests();
    ~CharacterControllerTests();

    void SetUp() override;
    void TearDown() override;
    void prepareSut();
    void createDummySkeleton();
    void addDummyClip(const std::string&, AnimationClipInfo::PlayType = AnimationClipInfo::PlayType::loop, bool = false);
    void initAnimations();

    void Update(Core::Time::Delta);
    void expectAnimsToBeSet(const std::vector<std::string>&);

    template <typename Event>
    void handleEvent(const Event& event)
    {
        LOG_DEBUG << "Current state: " << sut_->getCurrentStateName() << ", handleEvent : " << Utils::GetTypeName<Event>();
        sut_->handleEvent(event);
        LOG_DEBUG << "After event " << Utils::GetTypeName<Event>() << ", state: " << sut_->getCurrentStateName();
    }

    template <typename Event>
    void triggerAndExpect(const Event& event, const std::vector<std::string>& clipNames,
                          const std::vector<Core::Time::Delta>& updateTimes = {ADVANCED_TIME_TRANSITION_TIME})
    {
        handleEvent(event);
        for (auto updateTime : updateTimes)
            Update(updateTime);
        expectAnimsToBeSet(clipNames);
    }

    template <typename Event>
    void triggerAndExpect(const std::vector<std::string>& clipNames,
                          const std::vector<Core::Time::Delta>& updateTimes = {ADVANCED_TIME_TRANSITION_TIME},
                          const Event& event                                = Event{})
    {
        triggerAndExpect<Event>(event, clipNames, updateTimes);
    }

    template <typename Event>
    void expectIgnoreEvent()
    {
        const auto currentAnimName = animator_->getCurrentAnimationName();
        if (not velocityIsExpected)
        {
            expectNoMove();
        }

        if (not rotationIsExpected)
        {
            expectNoRotation();
        }
        triggerAndExpect<Event>({currentAnimName});
    }

    void expectNoMove();
    void expectNoRotation();
    void expectVelocity(const vec3& dir, const vec3& moveSpeed, const vec3& currentVelocity = vec3(0));
    void expectForwardVelocity(float speed);
    void expectLeftVelocity(float);
    Rotation createRotaion(float rotateSpeed, Core::Time::Delta deltaTime);
    void expectAnyRotation();
    void expectRotatation(Core::Time::Delta, float rotateSpeed);
    void expectRotationLeft(Core::Time::Delta = ADVANCED_TIME_TRANSITION_TIME);
    void expectRotationRight(Core::Time::Delta = ADVANCED_TIME_TRANSITION_TIME);
    void expectRotationLeft(float);
    void expectRotationRight(float);
    void expectRootboneRotation(const vec3&);

    Animator* animator_{nullptr};
    Rigidbody* rigidbody_{nullptr};
    CharacterController* sut_{nullptr};

    std::unique_ptr<GameEngine::Model> model_;
    GameEngine::Physics::ShapeId shapeId{1};
    GameEngine::Physics::RigidbodyId rigidbodyid{1};

    AttackAnimation* armedAttackClip1;
    AttackAnimation* armedAttackClip2;
    AttackAnimation* armedAttackClip3;
    AttackAnimation* disarmedAttackClip1;
    AttackAnimation* disarmedAttackClip2;
    AttackAnimation* disarmedAttackClip3;

    vec3 lastSetVelocity = vec3(0);
    bool rotationIsExpected{false};
    bool velocityIsExpected{false};

    std::pair<GameEngine::Physics::CollisionSubId, GameEngine::Physics::CollisionDetection> groundEnterSub{1, {}};
    std::pair<GameEngine::Physics::CollisionSubId, GameEngine::Physics::CollisionDetection> groundExitSub{2, {}};
};
