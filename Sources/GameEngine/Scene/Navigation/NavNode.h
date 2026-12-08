#pragma once
#include <algorithm>
#include <set>
#include <span>

#include "Types.h"

namespace GameEngine
{
struct NavNode
{
    int x{0}, y{0};
    float height{0.f};
    using GameObjectId = IdType;

    std::set<GameObjectId> obstacles;

    bool IsWalkable() const
    {
        return obstacles.empty();
    }

    bool IsWalkable(std::span<const IdType> ignoredObjects) const
    {
        return std::all_of(obstacles.begin(), obstacles.end(),
                           [&ignoredObjects](GameObjectId id)
                           { return std::find(ignoredObjects.begin(), ignoredObjects.end(), id) != ignoredObjects.end(); });
    }
};
}  // namespace GameEngine