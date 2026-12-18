#pragma once
#include <deque>
#include <mutex>

#include "AIControllerEvents.h"
#include "GameEngine/Components/Component.h"
#include "GameEngine/Components/ComponentCore.h"
#include "GameEngine/Scene/IGameplayEventListener.h"

namespace GameEngine
{
namespace Components
{
class HealthComponent;
class CharacterController;
class CharacterStatsComponent;
class RoutineComponent;
class ProfessionComponent;

DECLARE_COMPONENT(AIController), public IGameplayEventListener
{
public:
    // clang-format off
    BEGIN_FIELDS()
        FIELD_FLOAT(meleAttackFovDegrees)
        FIELD_FLOAT(meleAttackDistance)
    END_FIELDS()
    // clang-format on

    using EventQueue = std::deque<AIEvent>;

    AIController(ComponentContext&, GameObject&);
    ~AIController();

    void CleanUp() override;
    void ReqisterFunctions() override;
    void Reload() override;
    void HandleGameplayEvent(const GamePlayEvent&) override;

    void Init();
    void Update();

    template <typename Event>
    void pushEventToQueue(const Event& event)
    {
        std::lock_guard<std::mutex> lk(eventQueueMutex);
        eventQueue.push_back(event);
    }

    const std::vector<vec3>& getCurrentPath() const;
    float getMeleeAttackRadius() const;
    std::optional<float> getRangeAttackRadius() const;
    float getAttackFovDegrees() const;

private:
    void handleEvent(const AIEvent&);
    void processEvent();

private:
    EventQueue eventQueue;
    std::mutex eventQueueMutex;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    float meleAttackFovDegrees{30.f};
    float meleAttackDistance{1.f};
    std::optional<float> rangeAttackDistance{std::nullopt};
    std::optional<IdType> characterControllerEventSubId;

public:
    const Impl& getImpl() const;

public:
    void read(const TreeNode&) override;
    void write(TreeNode&) const override;
};
}  // namespace Components
}  // namespace GameEngine
