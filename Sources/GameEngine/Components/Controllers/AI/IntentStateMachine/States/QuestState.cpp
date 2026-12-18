#include "QuestState.h"

#include <Containers/Variant.h>
#include <Logger/Log.h>

#include "../IntentContext.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerEvents.h"
#include "GameEngine/Components/Dialogue/DialogueComponent.h"
#include "GameEngine/Narrative/Dialogs/DialogueManager.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Scene.hpp"

namespace GameEngine
{
namespace Components
{
QuestState::QuestState(IntentContext& context)
    : context{context}
{
}
void QuestState::onEnter()
{
    dialogIsStarted = false;
}
void QuestState::onEnter(const AI::Quests::Event& questEvent)
{
    handleEvent(questEvent);
}
void QuestState::update(const AI::Quests::Event& questEvent)
{
    handleEvent(questEvent);
}
void QuestState::handleEvent(const AI::Quests::Event& questEvent)
{
    if (not stateMachine)
    {
        machineContext.reset(new AI::Quests::Context{
            .gameObject = context.gameObject, .currentScene = context.currentScene, .controller = context.controller});
        stateMachine = std::make_unique<AI::Quests::StateMachine>(
            "AI::Quests::StateMachine", AI::Quests::IdleState{}, AI::Quests::DialogState{*machineContext},
            AI::Quests::MoveState{*machineContext}, AI::Quests::WaitState{});
    }

    //stateMachine->handle(questEvent);

    auto passEventToMachine = [&](const auto& event)
    {
        LOG_DEBUG << "[" << context.gameObject.GetName() << "] " << Utils::GetTypeName(event);
        stateMachine->handle(event);
    };
    std::visit(passEventToMachine, questEvent);
}
void QuestState::update(float)
{
}

void QuestState::onLeave()
{
}
}  // namespace Components
}  // namespace GameEngine
