#pragma once
#include <Time/Time.h>
#include <Types.h>

#include "Element.h"

namespace GameEngine
{
namespace GUI
{
class Animation
{
public:
    enum class Status
    {
        inProgress,
        done
    };

    using Duration  = float;
    using DeltaTime = float;
    using Update    = std::function<void(Element&, DeltaTime, Duration)>;

    Animation(std::unique_ptr<Element> elemet, Duration duration, Update update);
    Status update(Core::Time::Delta dt);
    void reset();

private:
    Update updateFunc;
    Duration duration    = 1.f;
    Duration elapsedTime = 0.f;
    std::unique_ptr<Element> element;
};
}  // namespace GUI
}  // namespace GameEngine
