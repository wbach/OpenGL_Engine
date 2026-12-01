
#include "FakePhysicsApi.h"

namespace GameEngine
{

// --------------------------------------------------
// Helpers
// --------------------------------------------------

FakePhysicsApi::RigidbodyData* FakePhysicsApi::FindRigidbody(const Physics::RigidbodyId& id)
{
    auto it = rigidbodies.find(id);
    if (it != rigidbodies.end())
    {
        return &it->second;
    }
    LOG_WARN << "Rigidbody with id " << id << " not found.";
    return nullptr;
}

const FakePhysicsApi::RigidbodyData* FakePhysicsApi::FindRigidbody(const Physics::RigidbodyId& id) const
{
    auto it = rigidbodies.find(id);
    if (it != rigidbodies.end())
    {
        return &it->second;
    }
    LOG_WARN << "Rigidbody with id " << id << " not found.";
    return nullptr;
}

Physics::ShapeId FakePhysicsApi::GenerateShapeId()
{
    return Physics::ShapeId{nextShapeId++};
}

Physics::RigidbodyId FakePhysicsApi::GenerateRigidbodyId()
{
    return Physics::RigidbodyId{nextRigidbodyId++};
}

bool FakePhysicsApi::HasRigidbody(const Physics::RigidbodyId& id) const
{
    return rigidbodies.contains(id);
}

bool FakePhysicsApi::HasShape(const Physics::ShapeId& id) const
{
    return shapes.contains(id);
}

// --------------------------------------------------
// Simulation
// --------------------------------------------------

const GraphicsApi::LineMesh& FakePhysicsApi::DebugDraw(const vec3&)
{
    return debugMesh;
}

void FakePhysicsApi::EnableSimulation()
{
    simulationEnabled = true;
}

void FakePhysicsApi::DisableSimulation()
{
    simulationEnabled = false;
}

// --------------------------------------------------
// Collider creation
// --------------------------------------------------

Physics::ShapeId FakePhysicsApi::CreateBoxColider(const vec3& position, const vec3& rotation, const vec3& size)
{
    auto id = GenerateShapeId();

    shapes.emplace(id, ShapeData{.position = position, .rotation = rotation, .scale = size});

    return id;
}

Physics::ShapeId FakePhysicsApi::CreateCylinderColider(const vec3& position, const vec3& rotation, const vec3& size)
{
    return CreateBoxColider(position, rotation, size);
}

Physics::ShapeId FakePhysicsApi::CreateSphereColider(const vec3& position, const vec3& rotation, float radius)
{
    return CreateBoxColider(position, rotation, vec3{radius * 2.0f});
}

Physics::ShapeId FakePhysicsApi::CreateCapsuleColider(const vec3& position, const vec3& rotation, float radius, float height)
{
    return CreateBoxColider(position, rotation, vec3{radius * 2.0f, height, radius * 2.0f});
}

Physics::ShapeId FakePhysicsApi::CreateTerrainColider(const vec3& position, const vec3& rotation, const HeightMap&)
{
    return CreateBoxColider(position, rotation, vec3{1.0f});
}

Physics::ShapeId FakePhysicsApi::CreateMeshCollider(const vec3& position, const std::vector<float>&, const IndicesVector&,
                                                    const vec3& scale, bool)
{
    return CreateBoxColider(position, vec3{0.0f}, scale);
}

// --------------------------------------------------
// Rigidbody
// --------------------------------------------------

Physics::RigidbodyId FakePhysicsApi::CreateRigidbody(const Physics::ShapeId& shapeId, GameObject& gameObject,
                                                     Physics::CollisionGroup, const Physics::RigidbodyProperties&, float mass,
                                                     std::atomic_bool& isActive)
{
    auto id = GenerateRigidbodyId();

    RigidbodyData data;
    data.shapeId    = shapeId;
    data.mass       = mass;
    data.gameObject = &gameObject;
    data.activeFlag = &isActive;

    // TODO:
    // Initialize transform from GameObject when needed.

    rigidbodies.emplace(id, std::move(data));

    return id;
}

void FakePhysicsApi::RemoveRigidBody(const Physics::RigidbodyId& id)
{
    if (!rigidbodies.contains(id))
        return;

    NotifyRigidbodyRemoved(id);

    rigidbodies.erase(id);

    for (auto it = collisionCallbacks.begin(); it != collisionCallbacks.end();)
    {
        if (it->second.rigidbodyId == id)
            it = collisionCallbacks.erase(it);
        else
            ++it;
    }
}

void FakePhysicsApi::RemoveShape(const Physics::ShapeId& id)
{
    shapes.erase(id);
}

// --------------------------------------------------
// Velocity
// --------------------------------------------------

void FakePhysicsApi::SetVelocityRigidbody(const Physics::RigidbodyId& id, const vec3& velocity)
{
    LOG_DEBUG << "SetVelocityRigidbody id=" << id << " velocity=" << velocity;
    if (auto* body = FindRigidbody(id))
        body->velocity = velocity;
}

void FakePhysicsApi::ApplyImpulse(const Physics::RigidbodyId& id, const vec3& impulse)
{
    LOG_DEBUG << "ApplyImpulse id=" << id << " impulse=" << impulse;
    if (auto* body = FindRigidbody(id))
    {
        if (body->mass > 0.0f)
            body->velocity += impulse / body->mass;
    }
}

void FakePhysicsApi::IncreaseVelocityRigidbody(const Physics::RigidbodyId& id, const vec3& velocity)
{
    if (auto* body = FindRigidbody(id))
        body->velocity += velocity;
}

std::optional<vec3> FakePhysicsApi::GetVelocity(const Physics::RigidbodyId& id)
{
    if (auto* body = FindRigidbody(id))
        return body->velocity;

    return std::nullopt;
}

// --------------------------------------------------
// Angular factor
// --------------------------------------------------

void FakePhysicsApi::SetAngularFactor(const Physics::RigidbodyId& id, float factor)
{
    SetAngularFactor(id, vec3{factor});
}

void FakePhysicsApi::SetAngularFactor(const Physics::RigidbodyId& id, const vec3& factor)
{
    if (auto* body = FindRigidbody(id))
        body->angularFactor = factor;
}

std::optional<vec3> FakePhysicsApi::GetAngularFactor(const Physics::RigidbodyId& id)
{
    if (auto* body = FindRigidbody(id))
        return body->angularFactor;

    return std::nullopt;
}

// --------------------------------------------------
// Transform
// --------------------------------------------------

void FakePhysicsApi::SetPosition(const Physics::RigidbodyId& id, const vec3& position)
{
    if (auto* body = FindRigidbody(id))
        body->transform.SetPosition(position);
}

void FakePhysicsApi::Translate(const Physics::RigidbodyId& id, const vec3& offset)
{
    if (auto* body = FindRigidbody(id))
    {
        auto currentPost = body->transform.GetPosition();
        body->transform.SetPosition(currentPost + offset);
    }
}

void FakePhysicsApi::SetRotation(const Physics::RigidbodyId& id, const vec3& rotation)
{
    if (auto* body = FindRigidbody(id))
    {
        Rotation rot(RadiansVec3{rotation});
        body->transform.SetRotation(rot);
    }
}

void FakePhysicsApi::SetRotation(const Physics::RigidbodyId& id, const Quaternion& rotation)
{
    if (auto* body = FindRigidbody(id))
        body->transform.SetRotation(rotation);
}

void FakePhysicsApi::SetRigidbodyScale(const Physics::RigidbodyId& id, const vec3& scale)
{
    if (auto* body = FindRigidbody(id))
        body->transform.SetScale(scale);
}

void FakePhysicsApi::SetShapeScale(const Physics::ShapeId& id, const vec3& scale)
{
    auto it = shapes.find(id);

    if (it != shapes.end())
        it->second.scale = scale;
}

std::optional<Quaternion> FakePhysicsApi::GetRotation(const Physics::RigidbodyId& id) const
{
    if (auto* body = FindRigidbody(id))
        return body->transform.GetRotation().value_;

    return std::nullopt;
}

std::optional<common::Transform> FakePhysicsApi::GetTransfrom(const Physics::RigidbodyId& id) const
{
    if (auto* body = FindRigidbody(id))
        return body->transform;

    return std::nullopt;
}

// --------------------------------------------------
// Queries
// --------------------------------------------------

std::optional<Physics::RayHit> FakePhysicsApi::RayTest(const vec3&, const vec3&) const
{
    return std::nullopt;
}

std::optional<BoundingBox> FakePhysicsApi::getBoundingBox(const Physics::RigidbodyId&) const
{
    return std::nullopt;
}

std::vector<IdType> FakePhysicsApi::getObjectsInBox(const vec3&, const vec3&) const
{
    return {};
}

// --------------------------------------------------
// Visualization
// --------------------------------------------------

void FakePhysicsApi::enableVisualizatedRigidbody(const Physics::RigidbodyId& id)
{
    if (auto* body = FindRigidbody(id))
        body->visualizationEnabled = true;
}

void FakePhysicsApi::disableVisualizatedRigidbody(const Physics::RigidbodyId& id)
{
    if (auto* body = FindRigidbody(id))
        body->visualizationEnabled = false;
}

void FakePhysicsApi::enableVisualizationForAllRigidbodys()
{
    for (auto& [id, body] : rigidbodies)
        body.visualizationEnabled = true;
}

void FakePhysicsApi::disableVisualizationForAllRigidbodys()
{
    for (auto& [id, body] : rigidbodies)
        body.visualizationEnabled = false;
}

// --------------------------------------------------
// Collision callbacks
// --------------------------------------------------

Physics::CollisionSubId FakePhysicsApi::setCollisionCallback(const Physics::RigidbodyId& id,
                                                             const Physics::CollisionDetection& detection)
{
    Physics::CollisionSubId callbackId{nextCollisionCallbackId++};

    collisionCallbacks.emplace(callbackId, CollisionCallback{id, detection});

    return callbackId;
}

void FakePhysicsApi::celarCollisionCallback(const Physics::CollisionSubId& id)
{
    collisionCallbacks.erase(id);
}

// --------------------------------------------------
// Removal observers
// --------------------------------------------------

MaybeId FakePhysicsApi::subscribeForRigidbodyRemove(const Physics::RigidbodyId& id, std::function<void()> callback)
{
    if (!HasRigidbody(id))
        return std::nullopt;

    const IdType observerId = nextObserverId++;

    removalObservers.emplace(observerId, RemovalObserver{id, std::move(callback)});

    return observerId;
}

void FakePhysicsApi::unsubscribeForRigidbodyRemove(IdType id)
{
    removalObservers.erase(id);
}

void FakePhysicsApi::NotifyRigidbodyRemoved(const Physics::RigidbodyId& id)
{
    std::vector<std::function<void()>> callbacks;

    for (const auto& [observerId, observer] : removalObservers)
    {
        if (observer.rigidbodyId == id)
            callbacks.push_back(observer.callback);
    }

    for (auto& callback : callbacks)
    {
        if (callback)
            callback();
    }

    for (auto it = removalObservers.begin(); it != removalObservers.end();)
    {
        if (it->second.rigidbodyId == id)
            it = removalObservers.erase(it);
        else
            ++it;
    }
}

// --------------------------------------------------
// Cleanup
// --------------------------------------------------

void FakePhysicsApi::Clear()
{
    std::vector<Physics::RigidbodyId> ids;

    for (const auto& [id, body] : rigidbodies)
        ids.push_back(id);

    for (const auto& id : ids)
        RemoveRigidBody(id);

    shapes.clear();
    collisionCallbacks.clear();
    removalObservers.clear();

    nextShapeId             = 1;
    nextRigidbodyId         = 1;
    nextObserverId          = 1;
    nextCollisionCallbackId = 1;
}

void FakePhysicsApi::Simulate(const Core::Time::Delta& deltaTime)
{
    if (not simulationEnabled)
    {
        LOG_DEBUG << "Simulation is disabled, skipping simulation step.";
        return;
    }

    const float dt = Core::Time::Sec(deltaTime);

    if (dt <= 0.0f)
    {
        return;
    }

    constexpr float velocityEpsilon = 0.0001f;

    for (auto& [id, body] : rigidbodies)
    {
        bool positionChanged = false;
        bool rotationChanged = false;

        // Linear movement
        if (glm::length(body.velocity) > velocityEpsilon)
        {
            auto position = body.transform.GetPosition();
            position += body.velocity * dt;
            body.transform.SetPosition(position);
            body.velocity *= std::exp(-body.linearDamping * dt);

            if (glm::length(body.velocity) < velocityEpsilon)
            {
                body.velocity = vec3(0.0f);
            }

            positionChanged = true;
        }

        // Angular movement
        const float angularSpeed = glm::length(body.angularVelocity);

        if (angularSpeed > velocityEpsilon)
        {
            const auto axis   = body.angularVelocity / angularSpeed;
            const float angle = angularSpeed * dt;

            const Quaternion deltaRotation = glm::angleAxis(angle, axis);
            body.transform.SetRotation(deltaRotation * body.transform.GetRotation().value_);
            body.angularVelocity *= std::exp(-body.angularDamping * dt);

            if (glm::length(body.angularVelocity) < velocityEpsilon)
            {
                body.angularVelocity = vec3(0.0f);
            }
            rotationChanged = true;
        }

        // Synchronize only when needed
        if (body.gameObject && (positionChanged || rotationChanged))
        {
            body.gameObject->SetWorldPositionRotationScale(body.transform.GetPosition(), body.transform.GetRotation(),
                                                           body.transform.GetScale());

            LOG_DEBUG << "Simulate Rigidbody id=" << id << " position=" << body.transform.GetPosition()
                      << " rotation=" << body.transform.GetRotation().value_ << " velocity=" << body.velocity
                      << " velocity length=" << glm::length(body.velocity) << " angularVelocity=" << body.angularVelocity
                      << " angularVelocity length=" << glm::length(body.angularVelocity);
        }
        else
        {
            LOG_DEBUG << "Simulate Rigidbody id=" << id << " no changes.";
        }
    }
}
void FakePhysicsApi::setLinearDamping(const Physics::RigidbodyId& id, float damping)
{
    if (auto* body = FindRigidbody(id))
        body->linearDamping = damping;
}
void FakePhysicsApi::setAngularDamping(const Physics::RigidbodyId& id, float damping)
{
    if (auto* body = FindRigidbody(id))
        body->angularDamping = damping;
}
float FakePhysicsApi::getLinearDamping(const Physics::RigidbodyId& id) const
{
    if (auto* body = FindRigidbody(id))
        return body->linearDamping;

    return 0.f;
}
float FakePhysicsApi::getAngularDamping(const Physics::RigidbodyId& id) const
{
    if (auto* body = FindRigidbody(id))
        return body->angularDamping;

    return 0.f;
}
float FakePhysicsApi::CalculateStoppingDistance(const Physics::RigidbodyId& id) const
{
    constexpr auto velocityEpsilon = 0.00001f;

    const auto* body = FindRigidbody(id);

    if (not body)
    {
        return 0.0f;
    }

    const auto speed = glm::length(body->velocity);
    if (speed <= velocityEpsilon)
    {
        return 0.0f;
    }

    if (body->linearDamping <= 0.0f)
    {
        return std::numeric_limits<float>::infinity();
    }

    return speed / body->linearDamping;
}
}  // namespace GameEngine
