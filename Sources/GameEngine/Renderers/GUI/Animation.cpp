#include "Animation.h"

namespace GameEngine
{
namespace GUI
{
Animation::Animation(std::unique_ptr<Element> elemet, Duration duration, Update update)
    : updateFunc{update}
    , duration{duration}
    , elapsedTime{0.f}
    , element{std::move(elemet)}
{
}
Animation::Status Animation::update(Core::Time::Delta dt)
{
    auto deltaTime = Core::Time::Sec(dt);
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
    elapsedTime = 0.f;
}
}  // namespace GUI
}  // namespace GameEngine
