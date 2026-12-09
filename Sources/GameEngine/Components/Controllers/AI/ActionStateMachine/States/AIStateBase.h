#pragma once
#include <Core/Fsm/Actions.h>

#include "../ActionAIEvents.h"

namespace GameEngine
{
namespace Components
{
struct AIControllerContext;

class AIStateBase
{
public:
    AIStateBase(AIControllerContext&);
    virtual ~AIStateBase() = default;

    void onEnter();
    void onLeave();

protected:
    enum class NavigationStatus
    {
        InProgress,
        Done,
        Failed
    };

    NavigationStatus updateNavigation();
    void startMoveTo(const MoveToTarget&);
    vec3 calculateMovementDirection(const vec3&) const;

protected:
    AIControllerContext& context_;
    AIMoveType requestedMoveType_;
};
}  // namespace Components
}  // namespace GameEngine
