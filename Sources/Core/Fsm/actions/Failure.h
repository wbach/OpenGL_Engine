#pragma once
#include <Logger/Log.h>

namespace Utils
{
namespace StateMachine
{
struct Failure
{
    template <typename Machine, typename State, typename Event>
    void execute(Machine& machine, State&, const Event& event)
    {
        if constexpr (requires { event.failureCallback(); })
        {
            if (event.failureCallback)
            {
                LOG_DEBUG << "[" << machine.name << "] "
                          << "Executing failure callback.";
                event.failureCallback();
            }
        }
    }
};
}  // namespace StateMachine
}  // namespace Utils
