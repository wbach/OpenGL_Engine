#pragma once
#include <Core/Fsm/Fsm.h>

#include "States/AimState.h"
#include "States/FollowingState.h"
#include "States/RotateableRunState.h"
#include "States/ScriptedState.h"
#include "States/TransitionState.h"

namespace GameEngine
{
namespace Components
{
namespace Camera
{
using ThridPersonCameraFsm =
    Utils::StateMachine::Fsm<FollowingState, RotateableRunState, AimState, TransitionState, ScriptedState>;
}
}  // namespace Components
}  // namespace GameEngine
