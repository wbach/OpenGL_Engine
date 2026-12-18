#include "DialogState.h"

#include "GameEngine/Narrative/Dialogs/DialogueManager.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Scene.hpp"

namespace GameEngine::Components::AI::Quests
{
DialogState::DialogState(Context& context)
    : context{context}
{
}
void DialogState::onEnter(const StartDialogue& event)
{
    startDialog(event);
}

// void QuestState::onLeave()
// {
//     if (dialogIsStarted)
//     {
//         if (auto dialogManager = context.currentScene.GetDialogueManager())
//         {
//             dialogManager->stopDialogue();
//             LOG_DEBUG << "startDialogue end";
//         }
//     }
// }

void DialogState::update(const StartDialogue& event)
{
    startDialog(event);
}
void DialogState::startDialog(const StartDialogue& event)
{
    if (auto dialogManager = context.currentScene.GetDialogueManager())
    {
        LOG_DEBUG << "startDialogue";
        dialogManager->startDialogue(event.sourceGameObject, event.targetComponent);
        LOG_DEBUG << "startDialogue end";
    }
}
}  // namespace GameEngine::Components::AI::Quests
