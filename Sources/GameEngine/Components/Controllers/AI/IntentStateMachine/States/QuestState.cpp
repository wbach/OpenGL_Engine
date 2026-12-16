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
void QuestState::onEnter(const QuestEvent& questEvent)
{
    handleEvent(questEvent);
}
void QuestState::update(const QuestEvent& questEvent)
{
    handleEvent(questEvent);
}
void QuestState::handleEvent(const QuestEvent& questEvent)
{
    std::visit(visitor{[&](const QuestStartDialogue& event)
                       {
                           LOG_DEBUG << "Start dialog: ";
                           LOG_DEBUG << "Source: " << event.sourceGameObject
                                     << " target : " << event.targetComponent.GetParentGameObject();
                           StartDialog(event);
                       },
                       [&](const QuestMoveToTarget& event)
                       {
                           LOG_DEBUG << "MoveToTarget target: "
                                     << std::visit(
                                            [](const auto& target) -> std::string
                                            {
                                                std::stringstream ss;
                                                ss << target;
                                                return ss.str();
                                            },
                                            event.target)
                                     << " moveType: " << magic_enum::enum_name(event.moveType);
                           context.controller.pushEventToQueue(
                               MoveToTarget{.target = event.target, .moveType = event.moveType, .onFailure = event.onFailure});
                       },
                       [&](const auto& event)
                       {
                           LOG_DEBUG << "Event type: " << Utils::GetTypeName(event);
                           // reactionStateMachine_->handle(event);
                       }},
               questEvent);
}
void QuestState::update(float)
{
}
void QuestState::StartDialog(const QuestStartDialogue& event)
{
    if (auto dialogManager = context.currentScene.GetDialogueManager())
    {
        LOG_DEBUG << "startDialogue";
        dialogManager->startDialogue(event.sourceGameObject, event.targetComponent);
        dialogIsStarted = true;
        LOG_DEBUG << "startDialogue end";
    }
}  // namespace Components
void QuestState::onLeave()
{
    if (dialogIsStarted)
    {
        if (auto dialogManager = context.currentScene.GetDialogueManager())
        {
            dialogManager->stopDialogue();
            dialogIsStarted = false;
            LOG_DEBUG << "startDialogue end";
        }
    }
}
}  // namespace Components
}  // namespace GameEngine
