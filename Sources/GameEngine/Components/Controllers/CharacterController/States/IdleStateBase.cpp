#include "IdleStateBase.h"

#include "../FsmContext.h"
#include "GameEngine/Components/Animation/Animator.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Components/Controllers/CharacterController/States/DialogState.h"
#include "GameEngine/Objects/GameObject.h"
#include "Logger/Log.h"
namespace GameEngine
{
namespace Components
{
IdleStateBase::IdleStateBase(FsmContext &context, const std::string &idleAnimName, std::optional<std::string> jointGroupName)
    : BaseState{context}
    , idleAnimName_{idleAnimName}
    , jointGroupName_{jointGroupName}
{
}

void IdleStateBase::onEnter()
{
    setIdleAnim();
}
void IdleStateBase::update(float)
{
}
void IdleStateBase::setIdleAnim()
{
    if (not idleAnimName_.empty())
    {
        context_.animator.ChangeAnimation(idleAnimName_, Animator::AnimationChangeType::smooth, PlayDirection::forward,
                                          jointGroupName_);
    }
    else
    {
        LOG_DEBUG << "[" << context_.gameObject.GetName() << "] "
                  << "not set";
    }
}

}  // namespace Components
}  // namespace GameEngine
