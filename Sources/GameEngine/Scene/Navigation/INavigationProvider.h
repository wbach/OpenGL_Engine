#pragma once
#include <Types.h>

#include <vector>

#include "EngineApi.h"

namespace GameEngine
{
namespace Physics
{
class IPhysicsApi;
}

class Model;
class BoundingBox;
class TerrainHeightGetter;
class ENGINE_API INavigationProvider
{
public:
    virtual ~INavigationProvider() = default;
    using IgnoredGameObjects       = std::vector<IdType>;

    virtual std::vector<vec3> CalculatePath(const vec3&, const vec3&, const IgnoredGameObjects& = {}) = 0;
    virtual void BakeTerrain(IdType, const TerrainHeightGetter&, float)                               = 0;
    virtual void AddObstacle(IdType, const BoundingBox&)                                              = 0;
    virtual void AddObstacle(IdType, Model&, const mat4&, float = 0.f)                                = 0;
    virtual void AddObstacle(IdType, Physics::IPhysicsApi&, IdType, const BoundingBox&, float = 0.f)  = 0;
    virtual void RemoveObstacle(IdType)                                                               = 0;
    virtual bool Raycast(const vec3& start, const vec3& end, const IgnoredGameObjects& = {})          = 0;
};
}  // namespace GameEngine
