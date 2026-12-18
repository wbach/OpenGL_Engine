#include <GameEngine/Components/Controllers/AI/AIController.h>
#include <GameEngine/Components/Controllers/AI/IntentStateMachine/IntentContext.h>
#include <GameEngine/Components/Controllers/AI/IntentStateMachine/IntentStateEvents.h>
#include <GameEngine/Components/Controllers/AI/IntentStateMachine/IntentStateMachine.h>
#include <GameEngine/Components/Controllers/AI/ReactionStateMachine/ReactionAIEvents.h>
#include <GameEngine/Components/Controllers/AI/RoutineComponent.h>
#include <GameEngine/Components/Controllers/CharacterController/CharacterController.h>
#include <gtest/gtest.h>

#include "Tests/UT/Components/BaseComponent.h"

using namespace GameEngine;
using namespace GameEngine::Components;

struct IntentStateMachineTests : public BaseComponentTestSchould
{
    NavigationManager navigationManager;
    RoutineComponent routineComponent_;
    AIController controller_;
    CharacterController characterController_;
    IntentContext intentContext_;
    IntentStateMachine sut_;

    std::vector<vec3> currentPath;

    IntentStateMachineTests()
        : BaseComponentTestSchould()
        , navigationManager{physicsApiMock_}
        , routineComponent_(context_, *obj_)
        , controller_(context_, *obj_)
        , characterController_(context_, *obj_)
        , intentContext_{.routineComponent    = &routineComponent_,
                         .gameObject          = *obj_,
                         .controller          = controller_,
                         .currentScene        = scene,
                         .navigationManager   = navigationManager,
                         .characterController = characterController_,
                         .currentPath         = currentPath}
        , sut_(RoutineState(intentContext_), ReactionState{intentContext_}, QuestState{intentContext_}, DeadState{})
    {
        routineComponent_.Awake();
    }

    template <typename State>
    void expectState()
    {
        EXPECT_TRUE(sut_.isCurrentStateOfType<State>()) << "Current state: " << sut_.getCurrentStateName();
    }

    template <typename Event>
    void handle(const Event& event)
    {
        sut_.handle(event);
    }
};

TEST_F(IntentStateMachineTests, StartsInRoutineState)
{
    expectState<RoutineState>();
}

TEST_F(IntentStateMachineTests, Routine_QuestTriggered_GoesToQuest)
{
    handle(AI::Quests::Event{});
    expectState<QuestState>();
}

TEST_F(IntentStateMachineTests, Routine_QuestTriggered_GoesToReactionDruringQuest)
{
    handle(AI::Quests::Event{});
    expectState<QuestState>();
    EXPECT_TRUE(routineComponent_.IsRoutineStateOfType<SuspendedState>());
    handle(ThreatEnded{});
    expectState<QuestState>();
}

TEST_F(IntentStateMachineTests, Routine_DeathEvent_GoesToDead)
{
    handle(EntityDiedEvent{});
    expectState<DeadState>();
}

TEST_F(IntentStateMachineTests, Routine_ReactionAIEvent_GoesToReaction)
{
    handle(ReactionAIEvent{NoiseHeard{}});
    expectState<ReactionState>();
    EXPECT_TRUE(routineComponent_.IsRoutineStateOfType<SuspendedState>());
    handle(ThreatEnded{});
    expectState<RoutineState>();
}

TEST_F(IntentStateMachineTests, Routine_UnrelatedEvents_StayInRoutine)
{
    handle(QuestEnded{});
    handle(ThreatEnded{});
    handle(NoiseHeard{});
    expectState<RoutineState>();
}

TEST_F(IntentStateMachineTests, Quest_QuestEnded_GoesToRoutine)
{
    handle(AI::Quests::Event{});
    handle(QuestEnded{});
    expectState<RoutineState>();
}

TEST_F(IntentStateMachineTests, Quest_EntityDiedEvent_GoesToDead)
{
    handle(AI::Quests::Event{});
    handle(EntityDiedEvent{});
    expectState<DeadState>();
}

TEST_F(IntentStateMachineTests, Quest_ReactionAIEvent_GoesToReaction)
{
    handle(AI::Quests::Event{});
    handle(ReactionAIEvent{DamageTaken{}});
    expectState<ReactionState>();
}

TEST_F(IntentStateMachineTests, Reaction_NoIntentTransitionsYet)
{
    handle(ReactionAIEvent{TargetSpotted{}});

    handle(AI::Quests::Event{});
    handle(QuestEnded{});
    handle(TargetLost{});

    expectState<ReactionState>();
}

TEST_F(IntentStateMachineTests, Dead_IsTerminal)
{
    handle(EntityDiedEvent{});

    handle(AI::Quests::Event{});
    handle(QuestEnded{});
    handle(ReactionAIEvent{TargetSpotted{}});
    handle(ThreatEnded{});

    expectState<DeadState>();
}
