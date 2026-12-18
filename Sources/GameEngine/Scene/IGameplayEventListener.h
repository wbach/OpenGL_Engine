#pragma once
#include "GamePlayEvents.h"

namespace GameEngine
{
class IGameplayEventListener
{
public:
    virtual ~IGameplayEventListener() = default;

    virtual void HandleGameplayEvent(const GamePlayEvent&) = 0;
};
};  // namespace GameEngine