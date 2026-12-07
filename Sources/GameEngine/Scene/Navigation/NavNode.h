#pragma once
#include <limits>
#include <set>
#include <span>

#include "Types.h"
#include <algorithm>


namespace GameEngine
{
struct NavNode
{
    int x{0}, y{0};
    using GameObjectId = IdType;

    std::set<GameObjectId> obstacles;
    float height{0.f};

    float gCost{std::numeric_limits<float>::max()};
    float hCost{0.f};
    NavNode* parent{nullptr};

    float fCost() const
    {
        return gCost + hCost;
    }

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