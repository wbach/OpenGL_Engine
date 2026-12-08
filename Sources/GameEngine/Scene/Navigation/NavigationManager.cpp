#include "NavigationManager.h"

#include <Containers/Variant.h>

#include <algorithm>
#include <limits>
#include <memory>
#include <mutex>

#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Components/Physics/Terrain/TerrainHeightGetter.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
#include "GameEngine/Components/Renderer/Terrain/TerrainRendererComponent.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Objects/Layer.h"
#include "GameEngine/Physics/IPhysicsApi.h"
#include "GameEngine/Resources/Models/BoundingBox.h"
#include "GameEngine/Scene/Navigation/GridNavigation.h"
#include "Logger/Log.h"

namespace GameEngine
{
namespace
{
const float defaultAgentRadius = 0.4f;
}

NavigationManager::NavigationManager(Physics::IPhysicsApi& physicsApi)
    : physicsApi(physicsApi)
{
}
std::shared_ptr<INavigationProvider> NavigationManager::GetNavigationProvider() const
{
    std::lock_guard lock(providerMutex);
    return navigationProvider;
}
std::vector<vec3> NavigationManager::CalculatePath(const vec3& start, const vec3& end)
{
    auto provider = GetNavigationProvider();
    return provider ? provider->CalculatePath(start, end) : std::vector<vec3>{};
}
std::vector<vec3> NavigationManager::CalculatePath(const GameObject& gameObject, const vec3& start, const vec3& end)
{
    auto provider = GetNavigationProvider();
    return provider ? provider->CalculatePath(start, end, {gameObject.GetId()}) : std::vector<vec3>{};
}
void NavigationManager::Update(const SceneNotifEvent& event)
{
    std::lock_guard lock(providerMutex);
    std::visit(visitor{[&](const AddGameObjectNotifEvent& e)
                       {
                           LOG_DEBUG << "";
                           if (not e.gameObject)
                               return;

                           if (e.gameObject->IsLayer(Layer::NoNavMesh))
                               return;

                           auto hasTerrainComponent = e.gameObject->HasComponent<Components::TerrainRendererComponent>();
                           auto hasRenderComponent  = e.gameObject->HasComponent<Components::RendererComponent>();
                           auto rigidbody           = e.gameObject->GetComponent<Components::Rigidbody>();

                           if (hasTerrainComponent)
                           {
                               staticObjects.insert({e.gameObject->GetId(), e.gameObject});
                               isDirty = true;
                           }
                           else if (rigidbody)
                           {
                               if (rigidbody->IsStatic())
                               {
                                   staticObjects.insert({e.gameObject->GetId(), e.gameObject});
                                   isDirty = true;
                               }
                               else
                               {
                                   LOG_DEBUG << "";
                                   dynamicObjects[e.gameObject->GetId()] = DynamicObjectInfo{
                                       .gameObject   = e.gameObject,
                                       .lastPosition = std::nullopt,
                                   };
                               }
                           }
                           else if (hasRenderComponent)
                           {
                               staticObjects.insert({e.gameObject->GetId(), e.gameObject});
                               isDirty = true;
                           }
                       },
                       [&](const ModifyGameObjectEvent& e) {}, [&](const ChangeParentEvent&) {},
                       [&](const ClearGameObjectsEvent&)
                       {
                           LOG_DEBUG << "";
                           staticObjects.clear();
                           dynamicObjects.clear();
                           navigationProvider.reset();
                           isDirty = false;
                       },
                       [&](const RemoveGameObjectEvent& e)
                       {
                           if (staticObjects.erase(e.gameObjectId))
                           {
                               isDirty = true;
                           }
                           else
                           {
                               dynamicObjects.erase(e.gameObjectId);
                           }

                           if (navigationProvider)
                               navigationProvider->RemoveObstacle(e.gameObjectId);
                           LOG_DEBUG << "Done";
                       }},
               event);
}
void NavigationManager::CaptureWorldState()
{
    std::lock_guard lock(providerMutex);
    for (auto& [id, info] : dynamicObjects)
    {
        if (not info.gameObject)
        {
            continue;
        }

        info.capturedPosition = info.gameObject->GetWorldTransform().GetPosition();

        auto rigidbody = info.gameObject->GetComponent<Components::Rigidbody>();
        if (not rigidbody or not rigidbody->GetId())
        {
            info.capturedBoundingBox.reset();
            continue;
        }

        info.capturedBoundingBox = physicsApi.getBoundingBox(rigidbody->GetId());
    }
}
void NavigationManager::Update()
{
    bool needRebuild = false;
    {
        std::lock_guard lock(providerMutex);
        needRebuild = isDirty;
        isDirty     = false;
    }

    if (needRebuild)
    {
        ReCreateProvider();
    }

    UpdateDynamicObjects();
}
void NavigationManager::ReCreateProvider()
{
    LOG_DEBUG << "";

    std::unordered_map<uint64_t, GameObject*> staticSnapshot;
    {
        std::lock_guard lock(providerMutex);
        staticSnapshot = staticObjects;
        for (auto& [id, info] : dynamicObjects)
        {
            info.grids.clear();
            info.lastPosition = vec3(std::numeric_limits<float>::max());
        }
    }

    Components::TerrainRendererComponent* terrain = nullptr;
    GameObject* terrainObj                        = nullptr;

    for (auto& [id, obj] : staticSnapshot)
    {
        if (auto t = obj->GetComponent<Components::TerrainRendererComponent>())
        {
            if (t->GetHeightMap())  // check is initalized
            {
                terrain    = t;
                terrainObj = obj;
                break;  // TO DO: all terrains on scene
            }
        }
    }

    if (not terrain)
    {
        std::lock_guard lock(providerMutex);
        navigationProvider.reset();
        return;
    }

    vec3 terrainScale = terrainObj->GetWorldTransform().GetScale();
    vec3 terrainPos   = terrainObj->GetWorldTransform().GetPosition();

    float cellSize = 0.5f;  // 1.f;  // 0.3f;
    int w          = static_cast<int>(terrainScale.x / cellSize);
    int h          = static_cast<int>(terrainScale.z / cellSize);
    vec3 origin    = terrainPos - (terrainScale * 0.5f);

    auto newProvider = std::make_shared<GridNavigation>(origin, w, h, cellSize);

    TerrainHeightGetter terrainHeightGetter(*terrain);
    newProvider->BakeTerrain(terrainObj->GetId(), terrainHeightGetter, 30.0f);

    int staticObstacleCount = 0;
    for (auto& [_, obj] : staticSnapshot)
    {
        if (obj == terrainObj)
            continue;

        if (auto maybRigidbody = obj->GetComponent<Components::Rigidbody>())
        {
            if (auto pBB = physicsApi.getBoundingBox(maybRigidbody->GetId()))
            {
                newProvider->AddObstacle(obj->GetId(), physicsApi, *maybRigidbody->GetId(), *pBB, defaultAgentRadius);
                staticObstacleCount++;
            }
            else
            {
                LOG_DEBUG << "BB not ready";
            }
        }
        // else if (auto maybeRendererComponent = obj->GetComponent<Components::RendererComponent>())
        // {
        //     auto model = maybeRendererComponent->GetModelWrapper().Get();
        //     if (not model)
        //     {
        //         LOG_DEBUG << "Model not ready";
        //         continue;
        //     }

        //     const auto& worldMatrix = obj->GetWorldTransform().CalculateCurrentMatrix();
        //     newProvider->AddObstacle(*model, worldMatrix, defaultAgentRadius);

        //     obstacleCount++;
        // }
    }

    {
        std::lock_guard lock(providerMutex);
        navigationProvider = std::move(newProvider);
    }

    LOG_INFO << "Navigation Grid Rebuilt: " << w << "x" << h << " cells, " << staticObstacleCount << " static obstacles.";
}
bool NavigationManager::Raycast(const vec3& start, const vec3& end,
                                const INavigationProvider::IgnoredGameObjects& ignoredGameObjects)
{
    auto provider = GetNavigationProvider();
    return provider ? provider->Raycast(start, end, ignoredGameObjects) : false;
}
void NavigationManager::UpdateDynamicObjects()
{
    auto provider = GetNavigationProvider();
    if (not provider)
    {
        LOG_DEBUG << "navigationProvider not set!";
        return;
    }

    struct DynamicSnapshot
    {
        IdType id;
        vec3 position;
        BoundingBox boundingBox;
        std::optional<vec3> lastPosition;
    };

    std::vector<DynamicSnapshot> dynamicSnapshot;
    {
        std::lock_guard lock(providerMutex);
        dynamicSnapshot.reserve(dynamicObjects.size());
        for (const auto& [id, info] : dynamicObjects)
        {
            if (not info.capturedPosition or not info.capturedBoundingBox)
            {
                continue;
            }

            dynamicSnapshot.push_back({id, *info.capturedPosition, *info.capturedBoundingBox, info.lastPosition});
        }
        LOG_DEBUG << "UpdateDynamicObjects dynamicObjects: " << dynamicObjects.size();
    }

    for (const auto& info : dynamicSnapshot)
    {
        bool updateNeeded = true;
        if (info.lastPosition.has_value())
        {
            auto notEqual = glm::epsilonNotEqual(info.position, *info.lastPosition, 0.001f);
            updateNeeded  = glm::any(notEqual);
        }

        if (not updateNeeded)
        {
            continue;
        }

        provider->RemoveObstacle(info.id);
        provider->AddObstacle(info.id, info.boundingBox);

        std::lock_guard lock(providerMutex);
        auto it = dynamicObjects.find(info.id);
        if (it != dynamicObjects.end())
        {
            it->second.lastPosition = info.position;
        }
    }
}
size_t NavigationManager::GetStaticObjectsCount() const
{
    std::lock_guard lock(providerMutex);
    return staticObjects.size();
}
size_t NavigationManager::GetDynamicObjectsCount() const
{
    std::lock_guard lock(providerMutex);
    return dynamicObjects.size();
}
bool NavigationManager::IsProviderCreated() const
{
    std::lock_guard lock(providerMutex);
    return navigationProvider != nullptr;
}
size_t NavigationManager::GetInitializedDynamicObjectsCount() const
{
    std::lock_guard lock(providerMutex);
    return std::count_if(dynamicObjects.begin(), dynamicObjects.end(),
                         [](const auto& pair) { return pair.second.lastPosition.has_value(); });
}
}  // namespace GameEngine
