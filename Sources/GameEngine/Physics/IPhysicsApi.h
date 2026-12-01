#pragma once
#include <Common/Transform.h>
#include <GraphicsApi/LineMesh.h>
#include <Types.h>

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <vector>

#include "GameEngine/Resources/Models/BoundingBox.h"
#include "PhysicsApiTypes.h"
#include "RayHit.h"
#include "RigidbodyProperty.h"
#include "ShapeType.h"
namespace GameEngine
{
class GameObject;
class HeightMap;
namespace Physics
{
struct CollisionContactInfo;

using CollisionContactInfos = std::vector<CollisionContactInfo>;
using CollisionsCallback    = std::function<void(const CollisionContactInfos&)>;
using Predicate             = std::function<bool(const CollisionContactInfo&)>;

struct CollisionDetection
{
    enum class Action
    {
        any,
        on,
        no,
        onEnter,
        onExit
    };
    enum class Type
    {
        single,
        repeat
    };
    Action action{Action::on};
    Type type{Type::single};
    bool lastContactState{false};

    CollisionsCallback callback;
    std::vector<IdType> ignoredList;
    Predicate predicate;
};

enum CollisionGroup : short
{
    None           = 0,
    Default        = 1,
    StaticObstacle = 2,
    Terrain        = 4,
    Player         = 8,
    All            = -1
};

class IPhysicsApi
{
public:
    virtual ~IPhysicsApi()                                                                          = default;
    virtual void Simulate(const Core::Time::Delta&)                                                 = 0;
    virtual const GraphicsApi::LineMesh& DebugDraw(const vec3&)                                     = 0;
    virtual void EnableSimulation()                                                                 = 0;
    virtual void DisableSimulation()                                                                = 0;
    virtual ShapeId CreateBoxColider(const PositionOffset&, const Scale&, const Size&)              = 0;
    virtual ShapeId CreateCylinderColider(const PositionOffset&, const Scale&, const Size&)         = 0;
    virtual ShapeId CreateSphereColider(const PositionOffset&, const Scale&, Radius)                = 0;
    virtual ShapeId CreateCapsuleColider(const PositionOffset&, const Scale&, Radius, float height) = 0;
    virtual ShapeId CreateTerrainColider(const PositionOffset&, const Scale&, const HeightMap&)     = 0;
    virtual ShapeId CreateMeshCollider(const PositionOffset&, const std::vector<float>& data, const IndicesVector&, const vec3&,
                                       bool)                                                        = 0;
    virtual RigidbodyId CreateRigidbody(const ShapeId&, GameObject&, CollisionGroup, const RigidbodyProperties&, float mass,
                                        std::atomic_bool&)                                          = 0;
    virtual void RemoveRigidBody(const RigidbodyId&)                                                = 0;
    virtual void RemoveShape(const ShapeId&)                                                        = 0;
    virtual void SetVelocityRigidbody(const RigidbodyId&, const vec3&)                              = 0;
    virtual void ApplyImpulse(const RigidbodyId&, const vec3&)                                      = 0;
    virtual void IncreaseVelocityRigidbody(const RigidbodyId&, const vec3& velocity)                = 0;
    virtual std::optional<vec3> GetVelocity(const RigidbodyId&)                                     = 0;
    virtual void SetAngularFactor(const RigidbodyId&, float)                                        = 0;
    virtual void SetAngularFactor(const RigidbodyId&, const vec3&)                                  = 0;
    virtual void SetRotation(const RigidbodyId&, const Quaternion&)                                 = 0;
    virtual std::optional<vec3> GetAngularFactor(const RigidbodyId&)                                = 0;
    virtual void SetRotation(const RigidbodyId&, const vec3&)                                       = 0;
    virtual void SetPosition(const RigidbodyId&, const vec3&)                                       = 0;
    virtual void Translate(const RigidbodyId&, const vec3&)                                         = 0;
    virtual void SetRigidbodyScale(const RigidbodyId&, const vec3&)                                 = 0;
    virtual void SetShapeScale(const ShapeId&, const vec3&)                                         = 0;
    virtual std::optional<Quaternion> GetRotation(const RigidbodyId&) const                         = 0;
    virtual std::optional<common::Transform> GetTransfrom(const RigidbodyId&) const                 = 0;
    virtual std::optional<RayHit> RayTest(const vec3&, const vec3&) const                           = 0;
    virtual void enableVisualizatedRigidbody(const RigidbodyId&)                                    = 0;
    virtual void disableVisualizatedRigidbody(const RigidbodyId&)                                   = 0;
    virtual void enableVisualizationForAllRigidbodys()                                              = 0;
    virtual void disableVisualizationForAllRigidbodys()                                             = 0;
    virtual MaybeId subscribeForRigidbodyRemove(const RigidbodyId&, std::function<void()>)          = 0;
    virtual void unsubscribeForRigidbodyRemove(IdType)                                              = 0;
    virtual CollisionSubId setCollisionCallback(const RigidbodyId&, const CollisionDetection&)      = 0;
    virtual void celarCollisionCallback(const CollisionSubId&)                                      = 0;
    virtual std::optional<BoundingBox> getBoundingBox(const RigidbodyId&) const                     = 0;
    virtual std::vector<IdType> getObjectsInBox(const vec3&, const vec3&) const                     = 0;
    virtual float getLinearDamping(const RigidbodyId&) const                                        = 0;
    virtual float getAngularDamping(const RigidbodyId&) const                                       = 0;
    virtual void setLinearDamping(const RigidbodyId&, float)                                        = 0;
    virtual void setAngularDamping(const RigidbodyId&, float)                                       = 0;
    virtual float CalculateStoppingDistance(const RigidbodyId&) const                               = 0;
};

using IPhysicsApiPtr = std::shared_ptr<IPhysicsApi>;
}  // namespace Physics

}  // namespace GameEngine
