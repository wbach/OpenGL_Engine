#include "AIController.h"

#include <Containers/Variant.h>
#include <Logger/Log.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include <limits>
#include <memory>
#include <variant>

#include "AIControllerContext.h"
#include "AIControllerImpl.inl"
#include "Containers/Blackboard.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"
#include "GameEngine/Components/Controllers/AI/ActionStateMachine/ActionAIEvents.h"
#include "GameEngine/Components/Controllers/AI/IntentStateMachine/IntentStateEvents.h"
#include "GameEngine/Components/Controllers/AI/ReactionStateMachine/ReactionAIEvents.h"
#include "GameEngine/Components/Controllers/AI/ReactionStateMachine/ReactionStateMachine.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"
#include "GameEngine/Scene/Scene.hpp"
#include "GameEngine/Time/DayNightCycle.h"
#include "Math/GLM/GLMUtils.h"
#include "ReactionStateMachine/ReactionStateMachine.h"
#include "RoutineComponent.h"
#include "Utils/Utils.h"
#include "magic_enum/magic_enum.hpp"

namespace GameEngine
{
namespace Components
{
namespace
{
const char* const CSTR_MELE_ATTACK_FOV_DEGREES = "meleAttackFovDegrees";
const char* const CSTR_MELE_ATTACK_DISTANCE    = "meleAttackDistance";
const char* const CSTR_RANGE_ATTACK_DISTANCE   = "rangeAttackDistance";
}  // namespace

REGISTER_COMPONENT(AIController)

AIController::AIController(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
{
    impl = std::make_unique<AIController::Impl>();
}
AIController::~AIController()
{
}
void AIController::CleanUp()
{
    if (not impl)
    {
        return;
    }

    if (characterControllerEventSubId)
    {
        impl->controllerContext_->characterController.unsubscribeForEvent(*characterControllerEventSubId);
        characterControllerEventSubId.reset();
    }
    impl->CleanUp();
}
void AIController::ReqisterFunctions()
{
    RegisterFunction(
        FunctionType::OnStart, [this]() { Init(); }, MakeDependencies<CharacterController>());
    RegisterFunction(FunctionType::Update, [this]() { Update(); });
}
void AIController::Reload()
{
    CleanUp();
    Init();
}
void AIController::Init()
{
    auto characterController = thisObject_.GetComponent<CharacterController>();

    if (not characterController)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] CharacterController not found";
        return;
    }

    characterControllerEventSubId = characterController->subscribeForEvent(
        [this](const auto& event)
        {
            std::visit(visitor{[this](const GameEngine::HurtEvent& event)
                               { pushEventToQueue(DamageTaken{.target = event.sourceOfDamage}); },
                               [&](const auto& e) { LOG_DEBUG << Utils::GetTypeName(e); }},
                       event);
        });

    impl->controllerContext_.reset(
        new AIControllerContext{.gameObject          = thisObject_,
                                .navigationManager   = componentContext_.navigationManager,
                                .characterController = *characterController,
                                .controller          = *this,
                                .anchorPosition_     = thisObject_.GetWorldTransform().GetPosition(),
                                .anchorRotation_     = thisObject_.GetWorldTransform().GetRotation().value_});

    LOG_DEBUG << "[" << thisObject_.GetName() << "] Create fsm";
    auto& context             = *impl->controllerContext_;
    impl->actionStateMachine_ = std::make_unique<ActionStateMachine>(
        "[" + thisObject_.GetName() + "][ActionStateMachine]", AIAmbientState{}, AIReturnState{context}, AIMoveToState{context});

    impl->intentContext_.reset(new IntentContext{.routineComponent    = thisObject_.GetComponent<RoutineComponent>(),
                                                 .gameObject          = thisObject_,
                                                 .controller          = *this,
                                                 .currentScene        = componentContext_.scene_,
                                                 .navigationManager   = componentContext_.navigationManager,
                                                 .characterController = *characterController,
                                                 .currentPath         = impl->controllerContext_->currentPath});

    impl->intentStateMachine_ = std::make_unique<IntentStateMachine>(
        "[" + thisObject_.GetName() + "][IntentStateMachine]", RoutineState{*impl->intentContext_},
        ReactionState{*impl->intentContext_}, QuestState{*impl->intentContext_}, DeadState{});

    LOG_DEBUG << "[" << thisObject_.GetName() << "] RoutineComponent " << (impl->intentContext_->routineComponent != nullptr);
}
void AIController::read(const TreeNode& input)
{
    ::Read(input.getChild(CSTR_MELE_ATTACK_FOV_DEGREES), meleAttackFovDegrees);
    ::Read(input.getChild(CSTR_MELE_ATTACK_DISTANCE), meleAttackDistance);
    ::Read(input.getChild(CSTR_RANGE_ATTACK_DISTANCE), rangeAttackDistance);
}

void AIController::write(TreeNode& node) const
{
    ::write(node.addChild(CSTR_MELE_ATTACK_FOV_DEGREES), meleAttackFovDegrees);
    ::write(node.addChild(CSTR_MELE_ATTACK_DISTANCE), meleAttackDistance);
    ::write(node.addChild(CSTR_RANGE_ATTACK_DISTANCE), rangeAttackDistance);
}
void AIController::Update()
{
    if (not IsActive())
        return;

    processEvent();

    if (impl->actionStateMachine_)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] AIController::Update: Updating ActionStateMachine";
        std::visit([&](auto statePtr) { statePtr->update(Core::Time::Sec(componentContext_.time_.deltaTime)); },
                   impl->actionStateMachine_->currentState);
    }

    if (impl->intentStateMachine_)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] AIController::Update: Updating IntentStateMachine";
        std::visit([&](auto statePtr) { statePtr->update(Core::Time::Sec(componentContext_.time_.deltaTime)); },
                   impl->intentStateMachine_->currentState);
    }
}
void AIController::processEvent()
{
    EventQueue tmpEventsQueue;

    int safetyCounter    = 0;
    const int maxBatches = 10;

    while (safetyCounter < maxBatches)
    {
        {
            std::lock_guard<std::mutex> lk(eventQueueMutex);
            if (eventQueue.empty())
            {
                return;
            }
            tmpEventsQueue = std::move(eventQueue);
        }

        for (auto& event : tmpEventsQueue)
        {
            handleEvent(event);
        }

        ++safetyCounter;
    }
}
void AIController::handleEvent(const AIEvent& aiEvent)
{
    std::visit(visitor{[&](const IntentAIEvent& event)
                       {
                           auto passEventToMachine = [&](const auto& e)
                           {
                               LOG_DEBUG << "[" << thisObject_.GetName() << "] " << Utils::GetTypeName(e);
                               impl->intentStateMachine_->handle(e);
                           };
                           std::visit(passEventToMachine, event);
                       },
                       [&](const ActionAIEvent& event)
                       {
                           auto passEventToMachine = [&](const auto& e)
                           {
                               LOG_DEBUG << "[" << thisObject_.GetName() << "] " << Utils::GetTypeName(e);
                               impl->actionStateMachine_->handle(e);
                           };
                           std::visit(passEventToMachine, event);
                       },
                       [&](const ReactionAIEvent& event)
                       {
                           LOG_DEBUG << "[" << thisObject_.GetName() << "] " << Utils::GetTypeName(event);
                           impl->intentStateMachine_->handle(event);
                       },
                       [&](const AI::Quests::Event& event)
                       {
                           LOG_DEBUG << "[" << thisObject_.GetName() << "] " << Utils::GetTypeName(event);
                           impl->intentStateMachine_->handle(event);
                       },
                       [&](const CombatStateEvent& event)
                       {
                           LOG_DEBUG << "[" << thisObject_.GetName() << "] " << Utils::GetTypeName(event);
                           impl->intentStateMachine_->handle(event);
                       }},
               aiEvent);
}

const std::vector<vec3>& AIController::getCurrentPath() const
{
    if (impl and impl->controllerContext_)
    {
        return impl->controllerContext_->currentPath;
    }

    static std::vector<vec3> result;
    return result;
};
float AIController::getMeleeAttackRadius() const
{
    return meleAttackDistance;
}
std::optional<float> AIController::getRangeAttackRadius() const
{
    return rangeAttackDistance;
}
const AIController::Impl& AIController::getImpl() const
{
    return *impl;
}
float AIController::getAttackFovDegrees() const
{
    return meleAttackFovDegrees;
}
void AIController::HandleGameplayEvent(const GamePlayEvent& gameplayEvent)
{
    std::visit(visitor{[&](const auto& event)
                       {
                           LOG_DEBUG << "[" << thisObject_.GetName()
                                     << "] Handle gameplay event: " << Utils::GetFullTypeName(event);
                           handleEvent(AI::Quests::DialogEnd{});
                       }},
               gameplayEvent);
}
}  // namespace Components
}  // namespace GameEngine
