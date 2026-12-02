#pragma once
#include "../CharacterControllerEvents.h"
#include "BaseState.h"

namespace GameEngine
{
namespace Components
{
class JointPoseUpdater;

struct FsmContext;

class IdleStateBase : virtual public BaseState
{
public:
    IdleStateBase(FsmContext&, const std::string&, std::optional<std::string> = std::nullopt);

    void onEnter();
    void update(float);

protected:
    void setIdleAnim();

protected:
    std::string idleAnimName_;
    std::optional<std::string> jointGroupName_;
};
}  // namespace Components
}  // namespace GameEngine
