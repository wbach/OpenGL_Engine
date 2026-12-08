#pragma once
#include <Types.h>

#include <memory>
#include <mutex>
#include <optional>
#include <unordered_map>
#include <vector>

#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Resources/Models/BoundingBox.h"
#include "GameEngine/Scene/SceneEvents.h"
#include "INavigationProvider.h"

namespace GameEngine
{
class Scene;
class ENGINE_API NavigationManager
{
public:
    NavigationManager(Physics::IPhysicsApi&);

    void CaptureWorldState();
    void Update();
    void Update(const SceneNotifEvent&);
    std::vector<vec3> CalculatePath(const vec3&, const vec3&);
    std::vector<vec3> CalculatePath(const GameObject&, const vec3&, const vec3&);
    std::shared_ptr<INavigationProvider> GetNavigationProvider() const;

    void ReCreateProvider();
    bool Raycast(const vec3&, const vec3&, const INavigationProvider::IgnoredGameObjects& = {});

    size_t GetDynamicObjectsCount() const;
    size_t GetInitializedDynamicObjectsCount() const;
    size_t GetStaticObjectsCount() const;
    bool IsProviderCreated() const;

private:
    void UpdateDynamicObjects();

private:
    struct DynamicObjectInfo
    {
        GameObject* gameObject{nullptr};
        std::optional<vec3> lastPosition;
        std::optional<vec3> capturedPosition;
        std::optional<BoundingBox> capturedBoundingBox;
        std::vector<int> grids;
    };

    Physics::IPhysicsApi& physicsApi;
    std::shared_ptr<INavigationProvider> navigationProvider;
    std::unordered_map<uint64_t, GameObject*> staticObjects;
    std::unordered_map<IdType, DynamicObjectInfo> dynamicObjects;

    bool isDirty{false};
    mutable std::mutex providerMutex;
};
}  // namespace GameEngine
