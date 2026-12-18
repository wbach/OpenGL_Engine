#pragma once
#include "GameEngine/Components/Controllers/AI/AIMoveType.h"

namespace GameEngine::Components
{
class DialogueComponent;
}

namespace GameEngine::Components::AI::Quests
{
struct MoveToTarget
{
    AIMoveTarget target;
    AIMoveType moveType{AIMoveType::RUN};

    std::function<void()> onFailure;
};
struct MoveToTargetComplete
{
};
struct StartDialogue
{
    GameObject &sourceGameObject;
    Components::DialogueComponent &targetComponent;
};
struct DialogEnd
{
};
struct Wait
{
};
struct Resume
{
};

using Event = std::variant<MoveToTarget, MoveToTargetComplete, StartDialogue, DialogEnd, Wait, Resume>;
}  // namespace GameEngine::Components::AI::Quests
