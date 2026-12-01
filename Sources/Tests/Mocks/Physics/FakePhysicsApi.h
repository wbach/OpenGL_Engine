
#pragma once

#include <Types.h>

#include <atomic>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

#include "GameEngine/Physics/IPhysicsApi.h"
#include "GameEngine/Resources/Textures/HeightMap.h"

namespace GameEngine
{

class FakePhysicsApi : public Physics::IPhysicsApi
{
public:
    FakePhysicsApi()           = default;
    ~FakePhysicsApi() override = default;

    // Simulation

    void Simulate(const Core::Time::Delta&) override;
    const GraphicsApi::LineMesh& DebugDraw(const vec3&) override;

    void EnableSimulation() override;
    void DisableSimulation() override;

    // Collider creation

    Physics::ShapeId CreateBoxColider(const vec3&, const vec3&, const vec3&) override;

    Physics::ShapeId CreateCylinderColider(const vec3&, const vec3&, const vec3&) override;

    Physics::ShapeId CreateSphereColider(const vec3&, const vec3&, float) override;

    Physics::ShapeId CreateCapsuleColider(const vec3&, const vec3&, float, float) override;

    Physics::ShapeId CreateTerrainColider(const vec3&, const vec3&, const HeightMap&) override;

    Physics::ShapeId CreateMeshCollider(const vec3&, const std::vector<float>&, const IndicesVector&, const vec3&, bool) override;

    // Rigidbody

    Physics::RigidbodyId CreateRigidbody(const Physics::ShapeId&, GameObject&, Physics::CollisionGroup,
                                         const Physics::RigidbodyProperties&, float, std::atomic_bool&) override;

    void RemoveRigidBody(const Physics::RigidbodyId&) override;
    void RemoveShape(const Physics::ShapeId&) override;

    // Velocity

    void SetVelocityRigidbody(const Physics::RigidbodyId&, const vec3&) override;

    void ApplyImpulse(const Physics::RigidbodyId&, const vec3&) override;

    void IncreaseVelocityRigidbody(const Physics::RigidbodyId&, const vec3&) override;

    std::optional<vec3> GetVelocity(const Physics::RigidbodyId&) override;

    // Angular factor

    void SetAngularFactor(const Physics::RigidbodyId&, float) override;

    void SetAngularFactor(const Physics::RigidbodyId&, const vec3&) override;

    std::optional<vec3> GetAngularFactor(const Physics::RigidbodyId&) override;

    // Transform

    void SetRotation(const Physics::RigidbodyId&, const vec3&) override;

    void SetRotation(const Physics::RigidbodyId&, const Quaternion&) override;

    void SetPosition(const Physics::RigidbodyId&, const vec3&) override;

    void Translate(const Physics::RigidbodyId&, const vec3&) override;

    void SetRigidbodyScale(const Physics::RigidbodyId&, const vec3&) override;

    void SetShapeScale(const Physics::ShapeId&, const vec3&) override;

    std::optional<Quaternion> GetRotation(const Physics::RigidbodyId&) const override;

    std::optional<common::Transform> GetTransfrom(const Physics::RigidbodyId&) const override;

    // Queries

    std::optional<Physics::RayHit> RayTest(const vec3&, const vec3&) const override;

    std::optional<BoundingBox> getBoundingBox(const Physics::RigidbodyId&) const override;

    std::vector<IdType> getObjectsInBox(const vec3&, const vec3&) const override;

    // Visualization

    void enableVisualizatedRigidbody(const Physics::RigidbodyId&) override;

    void disableVisualizatedRigidbody(const Physics::RigidbodyId&) override;

    void enableVisualizationForAllRigidbodys() override;
    void disableVisualizationForAllRigidbodys() override;

    // Collision callbacks

    Physics::CollisionSubId setCollisionCallback(const Physics::RigidbodyId&, const Physics::CollisionDetection&) override;

    void celarCollisionCallback(const Physics::CollisionSubId&) override;

    // Removal observers

    MaybeId subscribeForRigidbodyRemove(const Physics::RigidbodyId&, std::function<void()>) override;

    void unsubscribeForRigidbodyRemove(IdType) override;

    void setLinearDamping(const Physics::RigidbodyId&, float) override;
    void setAngularDamping(const Physics::RigidbodyId&, float) override;
    float getLinearDamping(const Physics::RigidbodyId&) const override;
    float getAngularDamping(const Physics::RigidbodyId&) const override;
    float CalculateStoppingDistance(const Physics::RigidbodyId&) const override;

    // Test helpers

    bool HasRigidbody(const Physics::RigidbodyId&) const;
    bool HasShape(const Physics::ShapeId&) const;

    void Clear();

private:
    struct ShapeData
    {
        vec3 position{};
        vec3 rotation{};
        vec3 scale{1.0f};
    };

    struct RigidbodyData
    {
        Physics::ShapeId shapeId;
        common::Transform transform{};

        vec3 velocity{};
        vec3 angularVelocity{};
        vec3 angularFactor{1.0f};
        float linearDamping{0.5f};
        float angularDamping{0.5f};

        float mass{1.0f};

        bool visualizationEnabled{false};

        GameObject* gameObject{nullptr};
        std::atomic_bool* activeFlag{nullptr};
    };

    struct RemovalObserver
    {
        Physics::RigidbodyId rigidbodyId;
        std::function<void()> callback;
    };

    struct CollisionCallback
    {
        Physics::RigidbodyId rigidbodyId;
        Physics::CollisionDetection detection;
    };

    RigidbodyData* FindRigidbody(const Physics::RigidbodyId&);

    const RigidbodyData* FindRigidbody(const Physics::RigidbodyId&) const;

    Physics::ShapeId GenerateShapeId();
    Physics::RigidbodyId GenerateRigidbodyId();

    void NotifyRigidbodyRemoved(const Physics::RigidbodyId&);

private:
    std::unordered_map<Physics::ShapeId, ShapeData> shapes;
    std::unordered_map<Physics::RigidbodyId, RigidbodyData> rigidbodies;

    std::unordered_map<IdType, RemovalObserver> removalObservers;

    std::unordered_map<Physics::CollisionSubId, CollisionCallback> collisionCallbacks;

    IdType nextShapeId{1};
    IdType nextRigidbodyId{1};
    IdType nextObserverId{1};
    IdType nextCollisionCallbackId{1};

    bool simulationEnabled{true};

    GraphicsApi::LineMesh debugMesh{};
};

}  // namespace GameEngine
