#include "WorkState.h"

#include "../../ProfessionComponent.h"
#include "../RoutineContext.h"
#include "GameEngine/Objects/GameObject.h"

namespace GameEngine
{
namespace Components
{
WorkState::WorkState(RoutineContext& context)
    : context{context}
{
    LOG_DEBUG << "[" << context.gameObject.GetName() << "]";
}
void WorkState::onEnter()
{
    LOG_DEBUG << "[" << context.gameObject.GetName() << "] Stop";

    if (context.profession_)
        context.profession_->Start();
}
void WorkState::onEnter(const WorkStarted& event)
{
    targetId = event.targetId;
    LOG_DEBUG << "[" << context.gameObject.GetName() << "] WorkStarted " << event.targetId;
}
void WorkState::update(const WorkStarted& event)
{
    targetId = event.targetId;
    LOG_DEBUG << "[" << context.gameObject.GetName() << "] WorkStarted " << event.targetId;
}
void WorkState::update(float)
{
    if (context.profession_)
    {
        context.profession_->ExecuteWork(targetId);
        // LOG_DEBUG << "[" << context.gameObject.GetName() << "] ExecuteWork " << workLocation;
    }
    else
    {
        // LOG_DEBUG << "[" << context.gameObject.GetName() << "] no profession";
    }
}
void WorkState::onLeave()
{
    LOG_DEBUG << "[" << context.gameObject.GetName() << "] Stop";

    if (context.profession_)
        context.profession_->Stop();
}
}  // namespace Components
}  // namespace GameEngine
