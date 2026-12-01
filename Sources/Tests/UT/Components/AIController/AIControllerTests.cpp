#include <GameEngine/Components/Controllers/AI/AIController.h>
#include <GameEngine/Components/Controllers/AI/Professions/ScoutProfessionComponent.h>
#include <GameEngine/Components/Controllers/AI/ReactionStateMachine/States/CombatState/CombatState.h>
#include <GameEngine/Components/Controllers/AI/RoutineComponent.h>
#include <GameEngine/Components/Controllers/CharacterController/CharacterController.h>
#include <GameEngine/Components/Gameplay/CharacterStats/CharacterStatsComponent.h>
#include <GameEngine/Components/Gameplay/HealthComponent.h>
#include <GameEngine/Components/Physics/CapsuleShape.h>
#include <GameEngine/Components/Physics/Rigidbody.h>
#include <GameEngine/Time/DayNightCycle.h>
#include <Time/Time.h>

#include <GameEngine/Components/Controllers/AI/AIControllerImpl.inl>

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
    void SimulateTimeSteps(int steps)
    {
        PrintCurrentTime();
        for (int i = 0; i < steps; ++i)
        {
            scene->FullUpdate(deltaTime);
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
            scene->FullUpdate(deltaTime);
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

        // Integer division rounded up.
        const auto steps = diff.count() / deltaTime.count() + (diff.count() % deltaTime.count() != 0);

        return steps;
    }

    void PrintCurrentTime()
    {
        LOG_DEBUG << scene->GetDayNightCycle();
    }

    void SetHour(const Core::Time::HourMinuteSecond& hour)
    {
        auto& dnc = scene->GetDayNightCycle();
        dnc.SetHourMinuteSecond(hour);
        PrintCurrentTime();
    }

    void PrepareSut()
    {
        auto gameObject = scene->CreateGameObject("SUT");

        gameObject->AddComponent<CharacterController>();
        gameObject->AddComponent<Rigidbody>();
        gameObject->AddComponent<CapsuleShape>();

        stats_      = &gameObject->AddComponent<CharacterStatsComponent>();
        routine_    = &gameObject->AddComponent<RoutineComponent>();
        profession_ = &gameObject->AddComponent<ScoutProfessionComponent>();
        sut_        = &gameObject->AddComponent<AIController>();

        scene->AddGameObject(std::move(gameObject));
        scene->ProcessEvents();

        routine_->AddStep(RoutineStep{.startHour     = static_cast<int>(SLEEP_START.hours().count()),
                                      .startMinute   = static_cast<int>(SLEEP_START.minutes().count()),
                                      .behaviorState = AIBehaviorState::Sleep});
        routine_->AddStep(RoutineStep{.startHour     = static_cast<int>(WORK_START.hours().count()),
                                      .startMinute   = static_cast<int>(WORK_START.minutes().count()),
                                      .behaviorState = AIBehaviorState::Work});
        routine_->InitializeStateMachine();

        auto& dnc = scene->GetDayNightCycle();
        dnc.SetDayLengthInSeconds(SECONDS_PER_DAY);
        scene->Start();

        const auto& impl = sut_->getImpl();
        reactionState    = &impl.intentStateMachine_->getState<ReactionState>();

        EXPECT_TRUE(routine_->IsRoutineStateOfType<WorkState>());
        EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
    }

    void SetUp() override
    {
        EngineBasedTest::SetUp();
        PrepareSut();
        PrintCurrentTime();
        LOG_DEBUG << "Test case started.";
    }

    AIController* sut_{nullptr};
    CharacterStatsComponent* stats_{nullptr};
    RoutineComponent* routine_{nullptr};
    ReactionState* reactionState{nullptr};
    ScoutProfessionComponent* profession_{nullptr};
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
    routine_->ClearSteps();
    routine_->AddStep(RoutineStep{.startHour = 7, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 7, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
    routine_->AddStep(RoutineStep{.startHour = 12, .startMinute = 0, .behaviorState = AIBehaviorState::Eat});
    routine_->AddStep(RoutineStep{.startHour = 12, .startMinute = 15, .behaviorState = AIBehaviorState::Work});
    routine_->AddStep(RoutineStep{.startHour = 15, .startMinute = 0, .behaviorState = AIBehaviorState::Rest});
    routine_->AddStep(RoutineStep{.startHour = 21, .startMinute = 0, .behaviorState = AIBehaviorState::Sleep});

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

    auto gameObject    = scene->CreateGameObject("Enemy");
    auto gameObjectPtr = gameObject.get();
    scene->AddGameObject(std::move(gameObject));
    scene->ProcessEvents();

    sut_->pushEventToQueue(DamageTaken{.target = gameObjectPtr});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<SuspendedState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<CombatState>());

    sut_->pushEventToQueue(TargetLost{});
    SimulateTimeSteps(1);

    EXPECT_TRUE(routine_->IsRoutineStateOfType<RestState>());
    EXPECT_TRUE(reactionState->isCurrentStateOfType<PassiveState>());
}
