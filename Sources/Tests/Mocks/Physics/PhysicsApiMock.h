#pragma once
#include <Types.h>
#include <gmock/gmock.h>

#include "GameEngine/Physics/IPhysicsApi.h"
#include "GameEngine/Resources/Textures/HeightMap.h"
#include "gmock/gmock.h"

namespace GameEngine
{
struct PhysicsApiMock : public Physics::IPhysicsApi
{
    MOCK_METHOD1(Simulate, void(const Core::Time::Delta&));
    MOCK_METHOD1(DebugDraw, const GraphicsApi::LineMesh&(const vec3&));
    MOCK_METHOD0(EnableSimulation, void());
    MOCK_METHOD0(DisableSimulation, void());
    MOCK_METHOD3(CreateBoxColider, Physics::ShapeId(const vec3&, const vec3&, const vec3&));
    MOCK_METHOD3(CreateCylinderColider, Physics::ShapeId(const vec3&, const vec3&, const vec3&));
    MOCK_METHOD3(CreateSphereColider, Physics::ShapeId(const vec3&, const vec3&, float));
    MOCK_METHOD4(CreateCapsuleColider, Physics::ShapeId(const vec3&, const vec3&, float, float));
    MOCK_METHOD3(CreateTerrainColider, Physics::ShapeId(const vec3&, const vec3&, const HeightMap&));
    MOCK_METHOD5(CreateMeshCollider,
                 Physics::ShapeId(const vec3&, const std::vector<float>&, const IndicesVector&, const vec3&, bool));
    MOCK_METHOD6(CreateRigidbody, Physics::RigidbodyId(const Physics::ShapeId&, GameObject&, Physics::CollisionGroup,
                                                       const Physics::RigidbodyProperties&, float, std::atomic_bool&));
    MOCK_METHOD1(RemoveRigidBody, void(const Physics::RigidbodyId&));
    MOCK_METHOD1(RemoveShape, void(const Physics::ShapeId&));
    MOCK_METHOD2(SetVelocityRigidbody, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(ApplyImpulse, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(IncreaseVelocityRigidbody, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD1(GetVelocity, std::optional<vec3>(const Physics::RigidbodyId&));
    MOCK_METHOD2(SetAngularFactor, void(const Physics::RigidbodyId&, float));
    MOCK_METHOD2(SetAngularFactor, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD1(GetAngularFactor, std::optional<vec3>(const Physics::RigidbodyId&));
    MOCK_METHOD2(SetRotation, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(SetRotation, void(const Physics::RigidbodyId&, const Quaternion&));
    MOCK_METHOD2(SetPosition, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(Translate, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(SetRigidbodyScale, void(const Physics::RigidbodyId&, const vec3&));
    MOCK_METHOD2(SetShapeScale, void(const Physics::ShapeId&, const vec3&));
    MOCK_CONST_METHOD1(GetRotation, std::optional<Quaternion>(const Physics::RigidbodyId&));
    MOCK_CONST_METHOD1(GetTransfrom, std::optional<common::Transform>(const Physics::RigidbodyId&));
    MOCK_CONST_METHOD2(RayTest, std::optional<Physics::RayHit>(const vec3&, const vec3&));
    MOCK_METHOD1(enableVisualizatedRigidbody, void(const Physics::RigidbodyId&));
    MOCK_METHOD1(disableVisualizatedRigidbody, void(const Physics::RigidbodyId&));
    MOCK_METHOD0(enableVisualizationForAllRigidbodys, void());
    MOCK_METHOD0(disableVisualizationForAllRigidbodys, void());
    MOCK_METHOD2(setCollisionCallback, Physics::CollisionSubId(const Physics::RigidbodyId&, const Physics::CollisionDetection&));
    MOCK_METHOD1(celarCollisionCallback, void(const Physics::CollisionSubId&));
    MOCK_METHOD(std::optional<BoundingBox>, getBoundingBox, (const Physics::RigidbodyId&), (const, override));
    MOCK_METHOD(std::vector<IdType>, getObjectsInBox, (const vec3&, const vec3&), (const, override));
    MOCK_METHOD(MaybeId, subscribeForRigidbodyRemove, (const Physics::RigidbodyId&, std::function<void()>), (override));
    MOCK_METHOD(void, unsubscribeForRigidbodyRemove, (IdType), (override));
    MOCK_METHOD(float, getLinearDamping, (const Physics::RigidbodyId&), (const, override));
    MOCK_METHOD(float, getAngularDamping, (const Physics::RigidbodyId&), (const, override));
    MOCK_METHOD(void, setLinearDamping, (const Physics::RigidbodyId&, float), (override));
    MOCK_METHOD(void, setAngularDamping, (const Physics::RigidbodyId&, float), (override));
    MOCK_METHOD(float, CalculateStoppingDistance, (const Physics::RigidbodyId&), (const, override));
};
}  // namespace GameEngine
