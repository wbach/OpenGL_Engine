#include "Animation.h"

namespace GameEngine
{
namespace GUI
{
Animation::Animation(std::unique_ptr<Element> elemet, ::Time::Nanoseconds duration, Update update)
    : updateFunc{update}
    , duration{duration}
    , elapsedTime{0}
    , element{std::move(elemet)}
{
}
Animation::Status Animation::update(::Time::Delta deltaTime)
{
    elapsedTime += deltaTime;

    if (element and updateFunc and elapsedTime < duration)
    {
        updateFunc(*element, deltaTime, elapsedTime);
        return Status::inProgress;
    }

    return Status::done;
}
void Animation::reset()
{
    elapsedTime = ::Time::Duration{0};
}
}  // namespace GUI
}  // namespace GameEngine
