#pragma once
#include <Core/Containers/IdPool.h>
#include <Types.h>

#include <memory>
#include <optional>

#include "GameEngine/Physics/IPhysicsApi.h"
#include "Task.h"

class btDynamicsWorld;
class btBroadphaseInterface;
class btConstraintSolver;
class btCollisionConfiguration;
class btDispatcher;

namespace GraphicsApi
{
class IGraphicsApi;
}  // namespace GraphicsApi

namespace GameEngine
{
namespace Physics
{
class BulletDebugDrawer;
namespace Bullet
{
struct Rigidbody;

class BulletAdapter : public IPhysicsApi
{
public:
    BulletAdapter();
    ~BulletAdapter() override;

    void Simulate(const Core::Time::Delta&) override;
    const GraphicsApi::LineMesh& DebugDraw(const vec3&) override;
    void EnableSimulation() override;
    void DisableSimulation() override;
    ShapeId CreateBoxColider(const PositionOffset&, const Scale&, const Size&) override;
    ShapeId CreateCylinderColider(const PositionOffset&, const Scale&, const Size&) override;
    ShapeId CreateSphereColider(const PositionOffset&, const Scale&, Radius) override;
    ShapeId CreateCapsuleColider(const PositionOffset&, const Scale&, Radius, float height) override;
    ShapeId CreateTerrainColider(const PositionOffset&, const Scale&, const HeightMap& heightMap) override;
    ShapeId CreateMeshCollider(const PositionOffset&, const std::vector<float>& data, const IndicesVector& indicies, const vec3&,
                               bool) override;
    RigidbodyId CreateRigidbody(const ShapeId&, GameObject&, CollisionGroup, const RigidbodyProperties&, float,
                                std::atomic_bool&) override;
    void RemoveRigidBody(const RigidbodyId&) override;
    void RemoveShape(const ShapeId&) override;
    void SetVelocityRigidbody(const RigidbodyId&, const vec3& velocity) override;
    void ApplyImpulse(const RigidbodyId&, const vec3& impulse) override;
    void IncreaseVelocityRigidbody(const RigidbodyId&, const vec3&) override;
    std::optional<vec3> GetVelocity(const RigidbodyId&) override;
    void SetAngularFactor(const RigidbodyId&, float) override;
    void SetAngularFactor(const RigidbodyId&, const vec3&) override;
    std::optional<vec3> GetAngularFactor(const RigidbodyId&) override;
    void SetRotation(const RigidbodyId&, const vec3&) override;
    void SetRotation(const RigidbodyId&, const Quaternion&) override;
    void SetPosition(const RigidbodyId&, const vec3&) override;
    void Translate(const RigidbodyId&, const vec3&) override;
    void SetRigidbodyScale(const RigidbodyId&, const vec3&) override;
    void SetShapeScale(const ShapeId&, const vec3&) override;
    std::optional<Quaternion> GetRotation(const RigidbodyId&) const override;
    std::optional<common::Transform> GetTransfrom(const RigidbodyId&) const override;
    std::optional<RayHit> RayTest(const vec3&, const vec3&) const override;
    void enableVisualizatedRigidbody(const RigidbodyId&) override;
    void disableVisualizatedRigidbody(const RigidbodyId&) override;
    void enableVisualizationForAllRigidbodys() override;
    void disableVisualizationForAllRigidbodys() override;
    CollisionSubId setCollisionCallback(const RigidbodyId&, const CollisionDetection&) override;
    void celarCollisionCallback(const CollisionSubId&) override;
    std::optional<BoundingBox> getBoundingBox(const RigidbodyId&) const override;
    std::vector<IdType> getObjectsInBox(const vec3&, const vec3&) const override;
    MaybeId subscribeForRigidbodyRemove(const RigidbodyId&, std::function<void()>) override;
    void unsubscribeForRigidbodyRemove(IdType) override;
    float getLinearDamping(const RigidbodyId&) const override;
    float getAngularDamping(const RigidbodyId&) const override;
    void setLinearDamping(const RigidbodyId&, float) override;
    void setAngularDamping(const RigidbodyId&, float) override;
    float CalculateStoppingDistance(const RigidbodyId&) const override;

private:
    void createWorld();
    void clearRigidbody(const Rigidbody&);
    void RemoveRigidBodyImpl(const RigidbodyId&);
    IdType addTask(Task::Action, std::optional<IdType> = std::nullopt);
    void removeTask(IdType);
    void executeTasks();
    CollisionContactInfos contactTest(const Rigidbody&);
    void checkCollisions();
    void stepSimulation(Core::Time::Delta);

private:
    std::unique_ptr<BulletDebugDrawer> bulletDebugDrawer_;
    std::unique_ptr<btDynamicsWorld> btDynamicWorld;
    std::unique_ptr<btBroadphaseInterface> btBroadPhase;
    std::unique_ptr<btConstraintSolver> btSolver;
    std::unique_ptr<btCollisionConfiguration> collisionConfiguration;
    std::unique_ptr<btDispatcher> btDispacher;

    float simulationStep_;
    bool simualtePhysics_;

    using Tasks = std::vector<Task>;
    mutable std::mutex dynamicWorldMutex;
    std::mutex tasksMutex;
    Tasks tasks;
    Tasks processing;

    struct Pimpl;
    std::unique_ptr<Pimpl> impl_;

    Utils::IdPool taskIdPool_;
    IdType terrainShapeVisualizationConfigParamSubId;
};
}  // namespace Bullet
}  // namespace Physics
}  // namespace GameEngine
