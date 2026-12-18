#include "MoveState.h"

#include <Logger/Log.h>

#include <magic_enum/magic_enum.hpp>

#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Controllers/AI/AIControllerEvents.h"

namespace GameEngine::Components::AI::Quests
{
MoveState::MoveState(Context& context)
    : context{context}
{
}
void MoveState::onEnter(const MoveToTarget& event)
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
        GameEngine::Components::MoveToTarget{.target = event.target, .moveType = event.moveType, .onFailure = event.onFailure});
}

}  // namespace GameEngine::Components::AI::Quests
