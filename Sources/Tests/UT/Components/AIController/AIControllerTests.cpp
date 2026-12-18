#include <Containers/Variant.h>
#include <GameEngine/Components/Animation/Animator.h>
#include <GameEngine/Components/Controllers/AI/AIController.h>
#include <GameEngine/Components/Controllers/AI/Professions/ScoutProfessionComponent.h>
#include <GameEngine/Components/Controllers/AI/ReactionStateMachine/States/CombatState/CombatState.h>
#include <GameEngine/Components/Controllers/AI/RoutineComponent.h>
#include <GameEngine/Components/Controllers/CharacterController/CharacterController.h>
#include <GameEngine/Components/Dialogue/DialogueComponent.h>
#include <GameEngine/Components/Gameplay/CharacterStats/CharacterStatsComponent.h>
#include <GameEngine/Components/Gameplay/HealthComponent.h>
#include <GameEngine/Components/Physics/CapsuleShape.h>
#include <GameEngine/Components/Physics/Rigidbody.h>
#include <GameEngine/Components/Renderer/Terrain/TerrainRendererComponent.h>
#include <GameEngine/Time/DayNightCycle.h>
#include <GameEngine/Time/GameTime.h>
#include <Time/Time.h>

#include <GameEngine/Components/Controllers/AI/AIControllerImpl.inl>
#include <GameEngine/Components/Renderer/Entity/RendererComponent.hpp>

#include "Tests/UT/EngineBasedTest.h"

using namespace GameEngine;
using namespace GameEngine::Components;
using namespace ::testing;

namespace
{
const Core::Time::Seconds SECONDS_PER_DAY{24 * 60 * 60};
const Core::Time::HourMinuteSecond SLEEP_START{Core::Time::MakeTime(22, 0, 0)};
const Core::Time::HourMinuteSecond WORK_START{Core::Time::MakeTime(6, 0, 0)};
}  // namespace

struct AIControllerTests : public EngineBasedTest
{
    AIControllerTests()
        : EngineBasedTest(true)
    {
    }
    void SimulateTimeSteps(int steps)
    {
        PrintCurrentTime();
        for (int i = 0; i < steps; ++i)
        {
            LOG_DEBUG << deltaTime.count();
            Update(deltaTime);
        }
        PrintCurrentTime();
    }

    void AdvanceMinutes(int minutes)
    {
        if (minutes > 0)
        {
            SimulateTimeSteps(minutes);
        }
    }
    void AdvanceToTime(const Core::Time::HourMinuteSecond& time)
    {
        LOG_DEBUG << scene->GetDayNightCycle() << ", Target time: " << time;
        auto steps = CalculateStepsToTime(time);
        if (steps > 0)
        {
            const auto lastDeltaTime = deltaTime;
            deltaTime                = Core::Time::Seconds(steps);
            SimulateTimeSteps(1);
            deltaTime = lastDeltaTime;
        }
        PrintCurrentTime();
    }

    void SimulateTimeStepsToTime(const Core::Time::HourMinuteSecond& time, AIBehaviorState expectedRoutineState)
    {
        const int steps = CalculateStepsToTime(time);

        for (int i = 0; i < steps; ++i)
        {
            Update(deltaTime);
            PrintCurrentTime();

            if (routine_->GetCurrentBehaviorState() != expectedRoutineState)
            {
                LOG_DEBUG << magic_enum::enum_name(routine_->GetCurrentBehaviorState())
                          << ", expected : " << magic_enum::enum_name(expectedRoutineState);
            }

            ASSERT_EQ(routine_->GetCurrentBehaviorState(), expectedRoutineState);
        }
    }

    std::int64_t CalculateStepsToTime(const Core::Time::HourMinuteSecond& time)
    {
        using Delta = Core::Time::Delta;

        constexpr auto DAY_DURATION = std::chrono::duration_cast<Delta>(std::chrono::hours{24});

        const Delta current = scene->GetDayNightCycle().GetTime();
        const Delta target  = time.to_duration();

        auto diff = target - current;
        if (diff < Delta::zero())
            diff += DAY_DURATION;

        if (diff == Delta::zero())
            return 0;

        if (deltaTime <= Delta::zero())
            throw std::runtime_error("deltaTime must be positive");

        return diff.count() / deltaTime.count() + (diff.count() % deltaTime.count() != 0);
    }

    void PrintCurrentTime()
    {
        LOG_DEBUG << scene->GetDayNightCycle().GetHourMinuteSecond();
    }

    void SetHour(const Core::Time::HourMinuteSecond& hour)
    {
        auto& dnc = scene->GetDayNightCycle();
        dnc.SetHourMinuteSecond(hour);
        PrintCurrentTime();
    }

    void PrepareSut()
    {
        auto gameObject = scene->CreateGameObject("SutGameObject");

        gameObject->AddComponent<CapsuleShape>();
        gameObject->AddComponent<RendererComponent>();

        auto& rigidbody = gameObject->AddComponent<Rigidbody>();
        rigidbody.setLinearDamping(10.f);

        characterController = &gameObject->AddComponent<CharacterController>();
        animator_           = &gameObject->AddComponent<Animator>();
        stats_              = &gameObject->AddComponent<CharacterStatsComponent>();
        routine_            = &gameObject->AddComponent<RoutineComponent>();
        profession_         = &gameObject->AddComponent<ScoutProfessionComponent>();
        sut_                = &gameObject->AddComponent<AIController>();

        stats_->faction = "OldCamp";

        scene->AddGameObject(std::move(gameObject));
        scene->ProcessEvents();

        routine_->AddStep(RoutineStep{.startHour     = static_cast<int>(SLEEP_START.hours().count()),
                                      .startMinute   = static_cast<int>(SLEEP_START.minutes().count()),
                                      .behaviorState = AIBehaviorState::Sleep});
        routine_->AddStep(RoutineStep{.startHour     = static_cast<int>(WORK_START.hours().count()),
                                      .startMinute   = static_cast<int>(WORK_START.minutes().count()),
                                      .behaviorState = AIBehaviorState::Work});
        routine_->InitializeStateMachine();

        scene->Start();

        const auto& impl = sut_->getImpl();
        reactionState    = &impl.intentStateMachine_->getState<ReactionState>();

        EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());
        EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
    }

    void PrepareAnimation()
    {
        std::string attackAnimationName = "DisarmedAttackAnimationClip";
        std::string idleAnimationName   = "DisarmedIdleAnimationClip";
        std::string runAnimationName    = "DisarmedRunAnimationClip";

        Animation::AnimationClip clip(attackAnimationName);
        const int DUMMY_FRAMES             = 4;
        const float DUMMY_FRAME_TIME_DELTA = 0.25f;
        for (int i = 0; i <= DUMMY_FRAMES; ++i)
        {
            clip.AddFrame(Animation::KeyFrame{{DUMMY_FRAME_TIME_DELTA * (float)i}, {{0, Animation::JointTransform{}}}});
        }

        animator_->AddAnimationClip(attackAnimationName, clip, AnimationClipInfo::PlayType::once, false);

        clip.SetName(idleAnimationName);
        animator_->AddAnimationClip(idleAnimationName, clip, AnimationClipInfo::PlayType::once, false);

        clip.SetName(runAnimationName);
        animator_->AddAnimationClip(runAnimationName, clip, AnimationClipInfo::PlayType::once, false);

        characterController->animationClipsNames_.disarmed.posture.stand.idle   = idleAnimationName;
        characterController->animationClipsNames_.disarmed.movement.run.forward = runAnimationName;
        characterController->animationClipsNames_.disarmed.attack.push_back(
            AttackAnimation{.clipsSequence = {{attackAnimationName}}, .stateType = PlayStateType::idle});

        characterController->Reload();
    }

    void PrepareScene()
    {
        auto& dnc = scene->GetDayNightCycle();
        dnc.SetDayLengthInSeconds(SECONDS_PER_DAY);
        PrepareTerrainObject();
    }

    void SetUp() override
    {
        EngineBasedTest::SetUp();

        PrepareScene();
        PrepareSut();
        Update(Core::Time::Delta::zero());
        PrintCurrentTime();
        LOG_DEBUG << "Test case started.";
    }

    void PrepareFullCycle()
    {
        routine_->ClearSteps();
        routine_->AddStep(RoutineStep{.startHour = 7, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
        routine_->AddStep(RoutineStep{.startHour = 7, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
        routine_->AddStep(RoutineStep{.startHour = 12, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
        routine_->AddStep(RoutineStep{.startHour = 12, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
        routine_->AddStep(RoutineStep{.startHour = 15, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});
        routine_->AddStep(RoutineStep{.startHour = 21, .startMinute = 0, .behaviorState = AIBehaviorState::Sleep});
    }

    GameObject* CreateCharacterGameObject(const std::string& name)
    {
        auto gameObject    = scene->CreateGameObject(name);
        auto gameObjectPtr = gameObject.get();
        gameObject->AddComponent<CharacterController>();
        gameObject->AddComponent<Rigidbody>();
        gameObject->AddComponent<CapsuleShape>();
        gameObject->AddComponent<HealthComponent>();
        gameObject->AddComponent<Animator>();
        gameObject->AddComponent<RendererComponent>();
        gameObject->AddComponent<CharacterStatsComponent>().faction = "NewCamp";
        scene->AddGameObject(std::move(gameObject));
        scene->ProcessEvents();
        return gameObjectPtr;
    }

    void PrepareTerrainObject()
    {
        if (scene->GetGameObject("Terrain"))
        {
            LOG_DEBUG << "Terrain object already exists in the scene.";
            return;
        }

        auto terrainObject     = scene->CreateGameObject("Terrain");
        auto& terrainComponent = terrainObject->AddComponent<TerrainRendererComponent>();
        Utils::Image heightMapImage(2048, 2048, 1);
        heightMapImage.allocateImage<float>();
        float tiledSize = 10.f;
        heightMap_      = std::make_unique<HeightMap>(*graphicsApi, TextureParameters{}, File{}, std::move(heightMapImage));
        terrainComponent.setTexture(*heightMap_, tiledSize, TerrainTextureType::heightmap);

        terrainObject->SetLayer(static_cast<uint32_t>(Layer::Terrain));
        terrainObject->SetWorldScale(vec3(1000));
        scene->AddGameObject(std::move(terrainObject));
        scene->ProcessEvents();
    }

    Animator* animator_{nullptr};
    AIController* sut_{nullptr};
    CharacterController* characterController{nullptr};
    CharacterStatsComponent* stats_{nullptr};
    RoutineComponent* routine_{nullptr};
    ReactionState* reactionState{nullptr};
    ScoutProfessionComponent* profession_{nullptr};
    std::unique_ptr<HeightMap> heightMap_{nullptr};
    Core::Time::Delta deltaTime{Core::Time::Ms(1000)};
};

TEST_F(AIControllerTests, Routine_SleepToWork)
{
    SetHour(Core::Time::MakeTime(21, 59, 59));

    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Work);

    AdvanceToTime(SLEEP_START);
    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Sleep);

    AdvanceToTime(WORK_START);
    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Work);
}

TEST_F(AIControllerTests, FullDayCycle_AllFourStates)
{
    PrepareFullCycle();

    SetHour(Core::Time::MakeTime(6, 0, 0));
    SimulateTimeStepsToTime(Core::Time::MakeTime(6, 59, 59), AIBehaviorState::Sleep);
    SimulateTimeStepsToTime(Core::Time::MakeTime(7, 14, 59), AIBehaviorState::Eat);
    SimulateTimeStepsToTime(Core::Time::MakeTime(11, 59, 59), AIBehaviorState::Work);
    SimulateTimeStepsToTime(Core::Time::MakeTime(12, 14, 59), AIBehaviorState::Eat);
    SimulateTimeStepsToTime(Core::Time::MakeTime(14, 59, 59), AIBehaviorState::Work);
    SimulateTimeStepsToTime(Core::Time::MakeTime(20, 59, 59), AIBehaviorState::Rest);
    SimulateTimeStepsToTime(Core::Time::MakeTime(6, 59, 59), AIBehaviorState::Sleep);
}

TEST_F(AIControllerTests, Jump_DailyCycleContinuity)
{
    routine_->AddStep(RoutineStep{.startHour = 12, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 14, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});

    SetHour(Core::Time::MakeTime(21, 59, 59));
    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Work);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());

    AdvanceToTime(Core::Time::MakeTime(22, 0, 0));
    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Sleep);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<SleepState>());

    AdvanceToTime(Core::Time::MakeTime(14, 0, 0));
    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Rest);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());
}

TEST_F(AIControllerTests, InterruptRoutineByDamageTakenEventAndBackWhenTargetLost)
{
    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
    routine_->AddStep(RoutineStep{.startHour = 15, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});

    SetHour(Core::Time::MakeTime(20, 13, 59));
    SimulateTimeSteps(1);

    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Rest);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());

    sut_->pushEventToQueue(DamageTaken{.target = CreateCharacterGameObject("Enemy")});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());

    sut_->pushEventToQueue(TargetLost{});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
}

TEST_F(AIControllerTests, TargetDieDuringAttackState)
{
    PrepareAnimation();

    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
    routine_->AddStep(RoutineStep{.startHour = 15, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});

    SetHour(Core::Time::MakeTime(20, 13, 59));
    SimulateTimeSteps(1);

    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Rest);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());

    profession_->detectionRadius = 10.0f;
    profession_->targetingMode   = ScoutProfessionComponent::AITargetingMode::AttackEverythingExceptSameRace;
    deltaTime                    = Core::Time::Delta{Core::Time::Ms(33)};
    auto enemy                   = CreateCharacterGameObject("Enemy");
    sut_->pushEventToQueue(DamageTaken{.target = enemy});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());
    auto combatState = reactionState->getState<CombatState>();

    const int maxSteps = 10000;
    for (int i = 0; i < maxSteps; ++i)
    {
        Update(deltaTime);

        if (combatState->isCurrentStateOfType<AttackState>())
        {
            LOG_DEBUG << " Is in AttackState";
            break;
        }
    }

    enemy->GetComponent<CharacterController>()->handleEvent(DeathEvent{});
    SimulateTimeSteps(100);  // wait for end attack event

    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
}

TEST_F(AIControllerTests, TargetDieDuringChaseState)
{
    PrepareAnimation();

    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 13, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
    routine_->AddStep(RoutineStep{.startHour = 15, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});

    SetHour(Core::Time::MakeTime(20, 13, 59));
    SimulateTimeSteps(1);

    ASSERT_EQ(routine_->GetCurrentBehaviorState(), AIBehaviorState::Rest);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());

    profession_->detectionRadius = 10.0f;
    profession_->targetingMode   = ScoutProfessionComponent::AITargetingMode::AttackEverythingExceptSameRace;
    deltaTime                    = Core::Time::Delta{Core::Time::Ms(33)};
    auto enemy                   = CreateCharacterGameObject("Enemy");
    sut_->pushEventToQueue(DamageTaken{.target = enemy});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());
    auto combatState = reactionState->getState<CombatState>();

    const int maxSteps = 10000;
    for (int i = 0; i < maxSteps; ++i)
    {
        Update(deltaTime);

        if (combatState->isCurrentStateOfType<ChaseState>())
        {
            LOG_DEBUG << " Is in AttackState";
            break;
        }
    }

    enemy->GetComponent<CharacterController>()->handleEvent(DeathEvent{});
    SimulateTimeSteps(100);  // wait for end attack event

    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
}

TEST_F(AIControllerTests, InterruptRoutineByTargetSpotedEventAndPanicWhenCannotAttack)
{
    // If animations are empty then should be panic
    characterController->animationClipsNames_.disarmed.attack.clear();
    characterController->animationClipsNames_.armed.attack.clear();

    PrepareFullCycle();

    SetHour(Core::Time::MakeTime(8, 13, 59));
    SimulateTimeSteps(1);

    sut_->GetParentGameObject().SetWorldPosition(vec3(0));

    profession_->detectionRadius = 10.0f;
    profession_->targetingMode   = ScoutProfessionComponent::AITargetingMode::AttackEverythingExceptSameRace;
    deltaTime                    = Core::Time::Delta{Core::Time::Ms(33)};

    EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());
    auto enemy = CreateCharacterGameObject("Enemy");
    enemy->SetWorldPosition(vec3(5, 0, 0));
    SimulateTimeSteps(2);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());

    const int maxSteps = 10000;
    for (int i = 0; i < maxSteps; ++i)
    {
        Update(deltaTime);

        if (reactionState->isCurrentStateOfType<PanicState>())
        {
            break;
        }
    }

    enemy->SetWorldPosition(vec3(100, 0, 0));

    for (int i = 0; i < maxSteps; ++i)
    {
        Update(Core::Time::Ms(100));

        if (reactionState->isCurrentStateOfType<PassiveState>())
        {
            break;
        }
    }

    Update(deltaTime);
    EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());
}

TEST_F(AIControllerTests, InterruptRoutineByTargetSpotedEventAndBackWhenTargetLost)
{
    PrepareFullCycle();
    PrepareAnimation();

    SetHour(Core::Time::MakeTime(8, 13, 59));
    SimulateTimeSteps(1);

    sut_->GetParentGameObject().SetWorldPosition(vec3(0));

    profession_->detectionRadius = 10.0f;
    profession_->targetingMode   = ScoutProfessionComponent::AITargetingMode::AttackEverythingExceptSameRace;
    deltaTime                    = Core::Time::Delta{Core::Time::Ms(33)};
    auto enemy                   = CreateCharacterGameObject("Enemy");

    characterController->subscribeForEvent(
        [&](const auto& event)
        {
            std::visit(visitor{[&](const GameEngine::EndAttackEvent&)
                               {
                                   LOG_DEBUG << "EndAttackEvent recevied. ";
                                   enemy->SetWorldPosition(vec3(100, 0, 0));
                               },
                               [&](const auto& e) { LOG_DEBUG << Utils::GetTypeName(e); }},
                       event);
        });

    EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());

    enemy->SetWorldPosition(vec3(5, 0, 0));
    SimulateTimeSteps(2);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());

    const int maxSteps = 10000;
    for (int i = 0; i < maxSteps; ++i)
    {
        Update(deltaTime);

        if (not reactionState->isCurrentStateOfType<CombatState>())
        {
            break;
        }
    }

    EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
}

TEST_F(AIControllerTests, StartQuestDialogDuringRoutine)
{
    PrepareFullCycle();
    SetHour(Core::Time::MakeTime(8, 13, 59));
    SimulateTimeSteps(1);
    auto npc                     = CreateCharacterGameObject("Npc");
    auto& targetDialogeComponent = npc->AddComponent<DialogueComponent>();
    SimulateTimeSteps(1);

    sut_->pushEventToQueue(Components::AI::Quests::StartDialogue{.sourceGameObject = sut_->GetParentGameObject(),
                                                                 .targetComponent  = targetDialogeComponent});
    SimulateTimeSteps(1);

    const auto& impl = sut_->getImpl();
    impl.intentStateMachine_->isCurrentStateOfType<QuestState>();
}