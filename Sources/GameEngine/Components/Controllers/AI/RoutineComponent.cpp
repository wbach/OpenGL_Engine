#include "RoutineComponent.h"

#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include <algorithm>
#include <optional>

#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Scene/Scene.hpp"
#include "ProfessionComponent.h"

namespace GameEngine
{
namespace Components
{
namespace
{
const char* const CSTR_SCHEDULE             = "schedule";
const char* const CSTR_STEP                 = "step";
const char* const CSTR_START_HOUR           = "start_hour";
const char* const CSTR_START_MINUTE         = "start_minute";
const char* const CSTR_STATE                = "state";
const char* const CSTR_TARGET_GAMEOBJECT_ID = "targetGameObjectId";
}  // namespace

void Read(const TreeNode& node, GameEngine::Components::RoutineStep& step)
{
    ::Read(node.getChild(CSTR_START_HOUR), step.startHour);
    ::Read(node.getChild(CSTR_START_MINUTE), step.startMinute);
    ::Read(node.getChild(CSTR_STATE), step.behaviorState);
    ::Read(node.getChild(CSTR_TARGET_GAMEOBJECT_ID), step.targetGameObjectId);
}

void write(TreeNode& node, const GameEngine::Components::RoutineStep& step)
{
    ::write(node.addChild(CSTR_START_HOUR), step.startHour);
    ::write(node.addChild(CSTR_START_MINUTE), step.startMinute);
    ::write(node.addChild(CSTR_STATE), step.behaviorState);
    ::write(node.addChild(CSTR_TARGET_GAMEOBJECT_ID), step.targetGameObjectId);
}

void Read(const TreeNode& node, std::vector<GameEngine::Components::RoutineStep>& steps)
{
    steps.clear();
    for (const auto& childNode : node.getChildren())
    {
        GameEngine::Components::RoutineStep step;
        Read(*childNode, step);
        steps.push_back(step);
    }
}

void write(TreeNode& node, const std::vector<GameEngine::Components::RoutineStep>& steps)
{
    for (const auto& step : steps)
    {
        auto& childNode = node.addChild(CSTR_STEP);
        write(childNode, step);
    }
}

REGISTER_COMPONENT(RoutineComponent)

RoutineComponent::RoutineComponent(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
    , context(RoutineContext{.profession_ = nullptr, .gameObject = gameObject})
{
    InitializeEditorStructures();
}

RoutineComponent::~RoutineComponent()
{
}

void RoutineComponent::InitializeEditorStructures()
{
    auto createRoutineStepElement = [](std::vector<RoutineStep>& steps)
    {
        steps.emplace_back();
        auto& newStep = steps.back();

        return CustomStructure{.name   = "RoutineStep",
                               .fields = {{"Start Hour", FieldType::Int, &newStep.startHour},
                                          {"Start Minute", FieldType::Int, &newStep.startMinute},
                                          MakeEnumField("AI State", &newStep.behaviorState),
                                          {"Target", FieldType::Int, &newStep.targetGameObjectId}}};
    };

    routineSteps_.createElement = [this, createRoutineStepElement]() { return createRoutineStepElement(schedule_); };

    auto initElements = [](std::vector<CustomStructure>& out, std::vector<RoutineStep>& steps)
    {
        for (auto& step : steps)
        {
            out.push_back(CustomStructure{.name   = "RoutineStep",
                                          .fields = {{"Start Hour", FieldType::Int, &step.startHour},
                                                     {"Start Minute", FieldType::Int, &step.startMinute},
                                                     MakeEnumField("AI State", &step.behaviorState),
                                                     {"Target", FieldType::Int, &step.targetGameObjectId}}});
        }
    };
    routineSteps_.initElements = [this, initElements](std::vector<CustomStructure>& out) { initElements(out, schedule_); };
}

RoutineAIEvent RoutineComponent::CreateEvent(const RoutineStep& step)
{
    switch (step.behaviorState)
    {
        case AIBehaviorState::Work:
            return WorkStarted{.targetId = step.targetGameObjectId};

        case AIBehaviorState::Eat:
            return MealStarted{.targetId = step.targetGameObjectId};

        case AIBehaviorState::Sleep:
            return SleepStarted{.targetId = step.targetGameObjectId};

        case AIBehaviorState::Rest:
            return RestStarted{.targetId = step.targetGameObjectId};
    }
    LOG_ERROR << "[" << thisObject_.GetName() << "] Invalid behaviorState: " << static_cast<int>(step.behaviorState);
    LOG_ERROR << "[" << thisObject_.GetName() << "] state: " << magic_enum::enum_name(step.behaviorState);
    throw std::runtime_error("Unknown routine behavior");
}

void RoutineComponent::InitializeStateMachine()
{
    LOG_WARN << "[" << thisObject_.GetName() << "] Create stateMachine";
    stateMachine_ = std::make_unique<RoutineStateMachine>(WorkState{context}, RestState{context}, EatState{context},
                                                          SleepState{context}, SuspendedState{});
}

void RoutineComponent::ReqisterFunctions()
{
    RegisterFunction(FunctionType::Awake, [this]() { Awake(); });
    RegisterFunction(FunctionType::Update, [this]() { Update(); });
}

void RoutineComponent::CleanUp()
{
    schedule_.clear();
    routineSteps_.clear();
    stateMachine_.reset();
}

void RoutineComponent::Reload()
{
    routineSteps_.init();
}

void RoutineComponent::Update()
{
    if (!stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] stateMachine_ not set";
        return;
    }

    const auto currentStep = UpdateAndGetCurrentStep(componentContext_.scene_.GetDayNightCycle());
    if (currentStep && currentStep->behaviorState != currentBehaviorState_)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] Behavior change: " << magic_enum::enum_name(currentStep->behaviorState);
        currentBehaviorState_ = currentStep->behaviorState;
        auto event            = CreateEvent(*currentStep);
        std::visit([&](auto e) { stateMachine_->handle(e); }, event);
    }

    std::visit([&](auto statePtr) { statePtr->update(Core::Time::Sec(componentContext_.time_.deltaTime)); },
               stateMachine_->currentState);
}

void RoutineComponent::RegisterProfession(ProfessionComponent& component)
{
    LOG_DEBUG << "[" << thisObject_.GetName() << "] RegisterProfession: " << component.GetTypeName();
    context.profession_ = &component;
}

void RoutineComponent::AddStep(const RoutineStep& step)
{
    schedule_.push_back(step);
    SortRoutineSteps();
    routineSteps_.init();
}

void RoutineComponent::ClearSteps()
{
    schedule_.clear();
    routineSteps_.init();
}

int RoutineStep::GetMinutesFromStartOfDay() const
{
    return (startHour * 60) + startMinute;
}

std::optional<RoutineStep> RoutineComponent::UpdateAndGetCurrentStep(const GameTime& gameTime)
{
    if (schedule_.empty())
        return std::nullopt;

    const auto currentMinutes = gameTime.GetMinutes().count();

    auto it = std::ranges::upper_bound(schedule_, currentMinutes, {}, &RoutineStep::GetMinutesFromStartOfDay);

    if (it == schedule_.begin())
        it = schedule_.end();

    --it;
    return *it;
}

void RoutineComponent::HandleEvent(const RoutineAIEvent& event)
{
    if (stateMachine_)
    {
        auto passEventToMachine = [&](const auto& e)
        {
            LOG_DEBUG << "[" << thisObject_.GetName() << "] HandleEvent: " << Utils::GetTypeName(e)
                      << " current state : " << stateMachine_->getCurrentStateName();
            stateMachine_->handle(e);
        };
        std::visit(passEventToMachine, event);
    }
    else
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] No stateMachine";
    }
}

void RoutineComponent::UpdateStateMachine(float deltaTime)
{
}

void RoutineComponent::read(const TreeNode& node)
{
    schedule_.clear();

    if (auto snode = node.getChild(CSTR_SCHEDULE))
    {
        Components::Read(*snode, schedule_);
    }

    SortRoutineSteps();
    routineSteps_.init();
}

void RoutineComponent::write(TreeNode& node) const
{
    if (!schedule_.empty())
    {
        Components::write(node.addChild(CSTR_SCHEDULE), schedule_);
    }
}

void RoutineComponent::SortRoutineSteps()
{
    std::sort(schedule_.begin(), schedule_.end(),
              [](const RoutineStep& a, const RoutineStep& b)
              { return a.GetMinutesFromStartOfDay() < b.GetMinutesFromStartOfDay(); });
}
void RoutineComponent::Awake()
{
    InitializeStateMachine();
}
}  // namespace Components
}  // namespace GameEngine
