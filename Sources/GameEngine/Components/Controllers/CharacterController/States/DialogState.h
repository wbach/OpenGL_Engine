#pragma once
#include "CharacterControllerCommonDefs.h"
#include "Disarmed.h"
#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Narrative/Dialogs/Fsm/DialogEvents.h"
#include "IdleStateBase.h"
#include "Stand.h"

namespace GameEngine
{
class DialogueManager;

namespace Components
{
class DialogState : public Disarmed,
                    public IdleStateBase,
                    public Stand,
                    public Utils::StateMachine::Will<
                        Utils::StateMachine::ByDefault<Utils::StateMachine::Nothing>,
                        Utils::StateMachine::On<DeathEvent, Utils::StateMachine::TransitionTo<DeathState>>,
                        Utils::StateMachine::On<StartFallingEvent, Utils::StateMachine::TransitionTo<FallingState>>,
                        Utils::StateMachine::On<HurtEvent, Utils::StateMachine::TransitionTo<HurtState>>,
                        Utils::StateMachine::On<StartDialogEvent, Utils::StateMachine::Update>,
                        Utils::StateMachine::On<EndDialogEvent, Utils::StateMachine::TransitionTo<DisarmedIdleState>>>
{
public:
    DialogState(FsmContext&, DialogueManager&);

    void onEnter(const StartDialogEvent&);

    using BaseState::update;
    void update(const StartDialogEvent&);

    void onLeave(const HurtEvent&);
    void onLeave(const StartFallingEvent&);
    void onLeave(const DeathEvent&);

private:
    DialogueManager& dialogueManager;
};
}  // namespace Components
}  // namespace GameEngine
