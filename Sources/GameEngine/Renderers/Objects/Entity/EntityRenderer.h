#pragma once
#include <GraphicsApi/IGraphicsApi.h>

#include <Threading/Mutex.hpp>
#include <set>
#include <unordered_map>
#include <vector>

#include "GameEngine/Renderers/IRenderer.h"
#include "GameEngine/Resources/ShaderBufferObject.h"
#include "GameEngine/Resources/ShaderBuffers/PerInstances.h"
#include "GameEngine/Resources/ShaderBuffers/PerObjectUpdate.h"

namespace GameEngine
{
struct Time;
class Mesh;
class Model;
class Entity;
class Projection;
class ModelWrapper;
class GeneralTexture;
struct RendererContext;
struct Material;
class ShaderProgram;

namespace Components
{
class Animator;
class RendererComponent;
}  // namespace Components

struct EntitySubscriber
{
    GameObject* gameObject{nullptr};
    std::vector<Components::RendererComponent*> renderComponents;
    Components::Animator* animator{nullptr};
};

using EnitySubscribers = std::vector<EntitySubscriber>;

class EntityRenderer
{
    struct GroupedEntities
    {
        struct RenderInstance
        {
            const EntitySubscriber* subscriber{nullptr};
            const Components::RendererComponent* renderComponent{nullptr};
        };

        std::unordered_map<Model*, std::vector<RenderInstance>> singleEntitiesToRender_;
        std::unordered_map<Model*, std::vector<std::vector<RenderInstance>>> groupsToRender_;
    };

public:
    EntityRenderer(RendererContext&);
    virtual ~EntityRenderer();

    void init();
    void cleanUp();
    void subscribe(GameObject&);
    void unSubscribe(GameObject&);
    void unSubscribe(const Components::IComponent&);
    void unSubscribeAll();

    uint32 renderEntitiesWithoutGrouping();
    uint32 renderEntityWithGrouping(ShaderProgram&, ShaderProgram&);

private:
    GroupedEntities groupEntities() const;

    void renderModel(const Components::RendererComponent&, const Components::Animator*, const Model&);
    void renderMesh(const Mesh&, const Material&);
    void bindMaterial(const Material&) const;
    void unBindMaterial(const Material&) const;
    void bindMaterialTexture(uint32, GeneralTexture*, bool) const;
    const std::pair<GraphicsApi::ID, const Material*> getMaterial(const Components::RendererComponent&, const Mesh&);

private:
    RendererContext& context_;

    std::unique_ptr<ShaderBufferObject<PerObjectUpdate>> perMeshBuffer_;
    std::unique_ptr<ShaderBufferObject<PerInstances>> perInstanceBuffer_;

    EnitySubscribers subscribes_;
    std::set<uint32> subscribesIds_;

    std::mutex subscriberMutex_;

    uint32 renderedMeshes_;
};

}  // namespace GameEngine
