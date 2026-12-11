#pragma once
#include <optional>

#include "Common.h"

namespace GameEngine
{
namespace Components
{
struct StateMachine;

const float DEFAULT_ANIMATION_TRANSITION_TIME{0.125f};

struct Context
{
    std::string owner;
    Pose& currentPose;
    StateMachine& machine;
    const JointGroupsIds& jointGroups;
    float transitionTime{DEFAULT_ANIMATION_TRANSITION_TIME};
    std::optional<uint32> montionRootJointId{std::nullopt};
    vec3 moveVectorForRootMontion{vec3(0.f)};
};
}  // namespace Components
}  // namespace GameEngine
