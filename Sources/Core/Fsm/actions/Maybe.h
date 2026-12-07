#pragma once

#include "Failure.h"
#include "Nothing.h"
#include "OneOf.h"

namespace Utils
{
namespace StateMachine
{
template <typename... Action>
struct Maybe : public OneOf<Action..., Nothing, Failure>
{
    using OneOf<Action..., Nothing, Failure>::OneOf;
};
}  // namespace StateMachine
}  // namespace Utils
