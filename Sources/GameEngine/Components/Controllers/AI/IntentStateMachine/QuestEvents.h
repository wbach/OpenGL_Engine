#pragma once
#include "GameEngine/Components/Controllers/AI/AIMoveType.h"

namespace GameEngine
{
namespace Components
{
class DialogueComponent;

struct QuestMoveToTarget
{
    AIMoveTarget target;
    AIMoveType moveType{AIMoveType::RUN};

    std::function<void()> onFailure;
};
struct QuestMoveToTargetComplete
{
};
struct QuestStartDialogue
{
    GameObject &sourceGameObject;
    Components::DialogueComponent &targetComponent;
};
using QuestEvent = std::variant<QuestMoveToTarget, QuestMoveToTargetComplete, QuestStartDialogue>;
}  // namespace Components
}  // namespace GameEngine
