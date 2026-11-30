#pragma once
#include <Core/Fsm/Fsm.h>

#include "States/CombatState/CombatState.h"
#include "States/PanicState.h"
#include "States/PassiveState.h"
#include "States/RetreatState.h"
#include "States/SurrenderedState.h"
#include "States/SuspiciousState.h"

namespace GameEngine
{
namespace Components
{
// clang-format off
using ReactionStateMachine =
    Utils::StateMachine::Fsm<
                            PassiveState,
                            SuspiciousState,
                            CombatState,
                            SurrenderedState,
                            PanicState,
                            RetreatState
                            >;
}
// clang-format on
}  // namespace GameEngine
