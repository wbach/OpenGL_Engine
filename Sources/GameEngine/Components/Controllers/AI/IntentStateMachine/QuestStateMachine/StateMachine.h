#pragma once
#include <Core/Fsm/Fsm.h>

#include "States/DialogState.h"
#include "States/IdleState.h"
#include "States/MoveState.h"
#include "States/WaitState.h"

namespace GameEngine::Components::AI::Quests
{
// clang-format off
using StateMachine =
    Utils::StateMachine::Fsm<
        IdleState,
        DialogState,
        MoveState,
        WaitState
    >;

// clang-format on
}  // namespace GameEngine::Components::AI::Quests
