#include "NavigationManager.h"

#include <Containers/Variant.h>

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
std::vector<vec3> NavigationManager::CalculatePath(const vec3& start, const vec3& end)
{
    std::lock_guard lk(providerMutex);
    return CalculatePathImpl(start, end);
}
std::vector<vec3> NavigationManager::CalculatePath(const GameObject& gameObject, const vec3& start, const vec3& end)
{
    std::lock_guard lk(providerMutex);
    if (navigationProvider)
    {
        return navigationProvider->CalculatePath(start, end, {gameObject.GetId()});
    }
    return {};
}
void NavigationManager::Update(const SceneNotifEvent& event)
{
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
void NavigationManager::Update()
{
    if (isDirty)
    {
        ReCreateProvider();
        isDirty = false;
    }

    UpdateDynamicObjects();
}
void NavigationManager::ReCreateProvider()
{
    LOG_DEBUG << "";
    std::lock_guard lk(providerMutex);
    Components::TerrainRendererComponent* terrain = nullptr;
    GameObject* terrainObj                        = nullptr;

    for (auto& [id, info] : dynamicObjects)
    {
        info.grids.clear();
        info.lastPosition = vec3(std::numeric_limits<float>::max());
    }

    for (auto& [id, obj] : staticObjects)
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
        navigationProvider.reset();
        return;
    }

    vec3 terrainScale = terrainObj->GetWorldTransform().GetScale();
    vec3 terrainPos   = terrainObj->GetWorldTransform().GetPosition();

    float cellSize = 0.5f;  // 1.f;  // 0.3f;
    int w          = static_cast<int>(terrainScale.x / cellSize);
    int h          = static_cast<int>(terrainScale.z / cellSize);
    vec3 origin    = terrainPos - (terrainScale * 0.5f);

    navigationProvider = std::make_unique<GridNavigation>(origin, w, h, cellSize);

    TerrainHeightGetter terrainHeightGetter(*terrain);
    navigationProvider->BakeTerrain(terrainObj->GetId(), terrainHeightGetter, 30.0f);

    int staticObstacleCount = 0;
    for (auto& [_, obj] : staticObjects)
    {
        if (obj == terrainObj)
            continue;

        if (auto maybRigidbody = obj->GetComponent<Components::Rigidbody>())
        {
            if (auto pBB = physicsApi.getBoundingBox(maybRigidbody->GetId()))
            {
                navigationProvider->AddObstacle(obj->GetId(), physicsApi, *maybRigidbody->GetId(), *pBB, defaultAgentRadius);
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
        //     navigationProvider->AddObstacle(*model, worldMatrix, defaultAgentRadius);

        //     obstacleCount++;
        // }
    }

    LOG_INFO << "Navigation Grid Rebuilt: " << w << "x" << h << " cells, " << staticObstacleCount << " static obstacles.";
}
std::shared_ptr<INavigationProvider> NavigationManager::GetNavigationProvider() const
{
    std::lock_guard<std::mutex> lock(providerMutex);
    return navigationProvider;
}
bool NavigationManager::Raycast(const vec3& start, const vec3& end,
                                const INavigationProvider::IgnoredGameObjects& ignoredGameObjects)
{
    std::lock_guard lk(providerMutex);
    if (not navigationProvider)
    {
        return false;
    }

    return navigationProvider->Raycast(start, end, ignoredGameObjects);
}
void NavigationManager::UpdateDynamicObjects()
{
    if (not navigationProvider)
    {
        LOG_DEBUG << "navigationProvider not set!";
        return;
    }

    LOG_DEBUG << "UpdateDynamicObjects dynamicObjects: " << dynamicObjects.size();
    for (auto& [id, info] : dynamicObjects)
    {
        auto* obj = info.gameObject;

        if (not obj)
            continue;

        auto currentPos = obj->GetWorldTransform().GetPosition();

        bool updateNeeded = true;
        if (info.lastPosition.has_value())
        {
            auto notEqual = glm::epsilonNotEqual(currentPos, *info.lastPosition, 0.001f);
            updateNeeded  = glm::any(notEqual);
        }

        if (updateNeeded)
        {
            auto rigidbody = obj->GetComponent<Components::Rigidbody>();
            if (not rigidbody)
                continue;

            std::lock_guard lk(providerMutex);

            LOG_DEBUG << "getBoundingBox";
            if (auto pBB = physicsApi.getBoundingBox(rigidbody->GetId()))
            {
                navigationProvider->RemoveObstacle(obj->GetId());
                navigationProvider->AddObstacle(obj->GetId(), physicsApi, *rigidbody->GetId(), *pBB, defaultAgentRadius);
                info.lastPosition = currentPos;
            }
            else
            {
                LOG_DEBUG << "Dynamic BB not ready for partial update : " << obj->GetName();
            }
        }
        else
        {
            LOG_DEBUG << obj->GetName() << " position of object not changed.";
        }
    }
}
std::vector<vec3> NavigationManager::CalculatePathImpl(const vec3& start, const vec3& end)
{
    if (not navigationProvider)
    {
        LOG_WARN << "navigationProvider is not ready";
    }
    return navigationProvider ? navigationProvider->CalculatePath(start, end) : std::vector<vec3>{};
}
size_t NavigationManager::GetStaticObjectsCount() const
{
    return staticObjects.size();
}
size_t NavigationManager::GetDynamicObjectsCount() const
{
    return dynamicObjects.size();
}
bool NavigationManager::IsProviderCreated() const
{
    return navigationProvider != nullptr;
}
size_t NavigationManager::GetInitializedDynamicObjectsCount() const
{
    return std::count_if(dynamicObjects.begin(), dynamicObjects.end(),
                         [](const auto& pair) { return pair.second.lastPosition.has_value(); });
}
}  // namespace GameEngine
