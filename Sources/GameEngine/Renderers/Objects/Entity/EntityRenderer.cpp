#include "EntityRenderer.h"

#include <Logger/Log.h>

#include <algorithm>

#include "GameEngine/Camera/Frustrum.h"
#include "GameEngine/Camera/ICamera.h"
#include "GameEngine/Components/Animation/Animator.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
#include "GameEngine/Engine/Configuration.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Renderers/RendererContext.h"
#include "GameEngine/Resources/IGpuResourceLoader.h"
#include "GameEngine/Resources/Models/Material.h"
#include "GameEngine/Resources/Models/ModelWrapper.h"
#include "GameEngine/Resources/ShaderBuffers/ShaderBuffersBindLocations.h"
#include "GameEngine/Resources/Textures/GeneralTexture.h"
#include "GameEngine/Shaders/ShaderProgram.h"

namespace GameEngine
{
EntityRenderer::EntityRenderer(RendererContext& context)
    : context_(context)
{
}

EntityRenderer::~EntityRenderer()
{
    LOG_DEBUG << "";
    unSubscribeAll();
    cleanUp();
}

uint32 EntityRenderer::renderEntitiesWithoutGrouping()
{
    renderedMeshes_ = 0;

    std::lock_guard<std::mutex> lk(subscriberMutex_);

    for (const auto& sub : subscribes_)
    {
        auto distance = glm::length(context_.camera_->GetPosition() - sub.gameObject->GetWorldTransform().GetPosition());

        for (auto renderComponent : sub.renderComponents)
        {
            if (not renderComponent or not renderComponent->IsActive())
            {
                continue;
            }

            if (auto model = renderComponent->GetModelWrapper().get(distance))
            {
                auto isVisible = context_.frustrum_.intersection(renderComponent->getWorldSpaceBoundingBox());
                if (isVisible)
                {
                    renderModel(*renderComponent, sub.animator, *model);
                }
            }
        }
    }

    return renderedMeshes_;
}

void EntityRenderer::init()
{
    perInstanceBuffer_ = std::make_unique<ShaderBufferObject<PerInstances>>(context_.graphicsApi_, PER_INSTANCES_BIND_LOCATION);
    perInstanceBuffer_->GpuLoadingPass();

    perMeshBuffer_ =
        std::make_unique<ShaderBufferObject<PerObjectUpdate>>(context_.graphicsApi_, PER_OBJECT_UPDATE_BIND_LOCATION);
    perMeshBuffer_->GpuLoadingPass();
}

void EntityRenderer::cleanUp()
{
    if (perInstanceBuffer_)
    {
        perInstanceBuffer_->ReleaseGpuPass();
        perInstanceBuffer_.reset();
    }
    if (perMeshBuffer_)
    {
        perMeshBuffer_->ReleaseGpuPass();
        perMeshBuffer_.reset();
    }
}

void EntityRenderer::subscribe(GameObject& gameObject)
{
    auto rendererComponents = gameObject.GetComponents<Components::RendererComponent>();

    if (rendererComponents.empty())
        return;

    for (auto iter = rendererComponents.begin(); iter != rendererComponents.end();)
    {
        auto rendererComponent = *iter;
        auto model             = rendererComponent->GetModelWrapper().Get(LevelOfDetail::L1);
        if (not model)
        {
            LOG_ERROR << "Model not exist in RendererComponent! gameObjectId: " << gameObject.GetId();
            iter = rendererComponents.erase(iter);
        }
        else
        {
            ++iter;
        }
    }

    if (rendererComponents.empty())
    {
        LOG_WARN << "No single model exist in renderer components in gameObjectId " << gameObject.GetId();
        return;
    }

    std::lock_guard<std::mutex> lk(subscriberMutex_);
    auto subscribersIter = std::find_if(subscribes_.begin(), subscribes_.end(),
                                        [id = gameObject.GetId()](const auto& sub) { return sub.gameObject->GetId() == id; });

    if (subscribersIter == subscribes_.end())
    {
        auto animator = gameObject.GetComponent<Components::Animator>();

        subscribes_.push_back(
            EntitySubscriber{.gameObject = &gameObject, .renderComponents = std::move(rendererComponents), .animator = animator});
        subscribesIds_.insert(gameObject.GetId());
    }
    else
    {
        auto& subscriber            = *subscribersIter;
        subscriber.renderComponents = std::move(rendererComponents);
    }
}

void EntityRenderer::unSubscribe(GameObject& gameObject)
{
    if (not subscribesIds_.count(gameObject.GetId()))
    {
        return;
    }
    std::lock_guard<std::mutex> lk(subscriberMutex_);
    for (auto iter = subscribes_.begin(); iter != subscribes_.end();)
    {
        if ((*iter).gameObject->GetId() == gameObject.GetId())
        {
            iter = subscribes_.erase(iter);
        }
        else
        {
            ++iter;
        }
    }
    subscribesIds_.erase(gameObject.GetId());
}

void EntityRenderer::unSubscribeAll()
{
    LOG_DEBUG << "subscribes_ size: " << subscribes_.size() << " subscribes_ clear";
    subscribes_.clear();
}

uint32 EntityRenderer::renderEntityWithGrouping(ShaderProgram& singleEntityShader, ShaderProgram& instancedEntityShader)
{
    renderedMeshes_ = 0;
    std::lock_guard<std::mutex> lk(subscriberMutex_);

    auto groupedEntities = groupEntities();

    if (not groupedEntities.singleEntitiesToRender_.empty())
    {
        singleEntityShader.Start();
        for (const auto& [model, subscribers] : groupedEntities.singleEntitiesToRender_)
        {
            for (auto& subscriber : subscribers)
            {
                for (auto& renderComponent : subscriber->renderComponents)
                    renderModel(*renderComponent, subscriber->animator, *model);
            }
        }
    }

    if (not groupedEntities.groupsToRender_.empty())
    {
        instancedEntityShader.Start();
        for (const auto& [model, group] : groupedEntities.groupsToRender_)
        {
            for (auto& subscribers : group)
            {
                const auto perInstancesApiId = perInstanceBuffer_->GetGraphicsObjectId();
                const auto perMeshApiId      = perMeshBuffer_->GetGraphicsObjectId();

                if (perInstancesApiId and perMeshApiId)
                {
                    auto& data = perInstanceBuffer_->GetData();
                    context_.graphicsApi_.BindShaderBuffer(*perInstancesApiId);

                    for (size_t i = 0; i < subscribers.size(); ++i)
                    {
                        auto& sub          = subscribers[i];
                        data.transforms[i] = context_.graphicsApi_.PrepareMatrixToLoad(
                            sub->gameObject->GetWorldTransform().CalculateCurrentMatrix());
                    }
                    perInstanceBuffer_->UpdateGpuPass();

                    for (const auto& mesh : model->GetMeshes())
                    {
                        if (not mesh.GetGraphicsObjectId())
                            continue;

                        if (const auto& meshBuffer = mesh.GetMaterialShaderBufferId())
                        {
                            context_.graphicsApi_.BindShaderBuffer(*meshBuffer);
                        }

                        perMeshBuffer_->GetData().TransformationMatrix =
                            context_.graphicsApi_.PrepareMatrixToLoad(mesh.GetMeshTransform());
                        perMeshBuffer_->UpdateGpuPass();
                        context_.graphicsApi_.BindShaderBuffer(*perMeshApiId);

                        // for (size_t i = 0; i < subscribers.size(); ++i)
                        // {
                        //     auto& sub = subscribers[i];
                        //     if (sub->renderComponent->GetCustomMaterials().size() > 0)
                        //     {
                        //         LOG_WARN << "Custom material not supported with grouping renderer. gameObject: "
                        //                  << sub->gameObject->GetName() << ", model :" << model->GetFile().GetFilename();
                        //     }
                        // }

                        bindMaterial(mesh.GetMaterial());
                        context_.graphicsApi_.RenderMeshInstanced(*mesh.GetGraphicsObjectId(),
                                                                  static_cast<uint32>(subscribers.size()));
                        unBindMaterial(mesh.GetMaterial());
                        renderedMeshes_ += static_cast<uint32>(subscribers.size());
                    }
                }
            }
        }
    }

    if (not groupedEntities.singleEntitiesToRender_.empty() or not groupedEntities.groupsToRender_.empty())
    {
        instancedEntityShader.Stop();
    }

    return renderedMeshes_;
}

EntityRenderer::GroupedEntities EntityRenderer::groupEntities() const
{
    GroupedEntities result;
    for (const auto& sub : subscribes_)
    {
        auto distance = glm::length(context_.camera_->GetPosition() - sub.gameObject->GetWorldTransform().GetPosition());

        for (const auto& renderComponent : sub.renderComponents)
        {
            if (auto model = renderComponent->GetModelWrapper().get(distance))
            {
                // TO DO : fix
                // const auto& objectTransform = sub.gameObject->GetWorldTransform();
                // auto radius                 = glm::compMax(objectTransform.GetScale());

                // BoundingBox translateBoundingBox(const BoundingBox& modelBB, const mat4& transform)
                //{
                //     auto newMin = transform * vec4(modelBB.min(), 1.f);
                //     auto newMax = transform * vec4(modelBB.max(), 1.f);
                //     return BoundingBox();
                // }

                // auto isVisible = context_.frustrum_.intersection(translateBoundingBox(model->getBoundingBox(),
                // objectTransform.GetMatrix()));
                // if (not isVisible)
                //    continue;

                if ((sub.animator and model->getSkeleton()))
                {
                    auto classificatedToSingleIter = result.singleEntitiesToRender_.find(model);
                    if (classificatedToSingleIter != result.singleEntitiesToRender_.end())
                    {
                        classificatedToSingleIter->second.push_back(&sub);
                    }
                    else
                    {
                        result.singleEntitiesToRender_.insert({model, {&sub}});
                    }
                }
                else
                {
                    auto classificatedToSingleIter = result.singleEntitiesToRender_.find(model);
                    if (classificatedToSingleIter != result.singleEntitiesToRender_.end())
                    {
                        if (classificatedToSingleIter->second.size() > 1)
                        {
                            LOG_WARN << "Multiple single should be only for animated models";
                            continue;
                        }

                        result.groupsToRender_.insert(
                            {classificatedToSingleIter->first, {{classificatedToSingleIter->second.front(), &sub}}});
                        result.singleEntitiesToRender_.erase(classificatedToSingleIter);
                    }
                    else
                    {
                        auto iter = result.groupsToRender_.find(model);
                        if (iter != result.groupsToRender_.end())
                        {
                            if (iter->second.back().size() >= MAX_INSTANCES)
                            {
                                iter->second.push_back({&sub});
                            }
                            else
                            {
                                iter->second.back().push_back(&sub);
                            }
                        }
                        else
                        {
                            result.singleEntitiesToRender_.insert({model, {&sub}});
                        }
                    }
                }
            }
        }
    }
    return result;
}

void EntityRenderer::renderModel(const Components::RendererComponent& renderComponent, const Components::Animator* animator,
                                 const Model& model)
{
    if (animator and model.getSkeleton())
    {
        const auto& perPoseBuffer = animator->getPerPoseBufferId(renderComponent);

        if (perPoseBuffer)
            context_.graphicsApi_.BindShaderBuffer(*perPoseBuffer);
    }

    const auto& meshes = model.GetMeshes();
    for (const auto& mesh : meshes)
    {
        if (not mesh.GetGraphicsObjectId())
        {
            LOG_ERROR << "not mesh.GetGraphicsObjectId()";
            continue;
        }

        const auto& [materialShaderBufferId, materialData] = getMaterial(renderComponent, mesh);

        if (materialShaderBufferId)
        {
            context_.graphicsApi_.BindShaderBuffer(*materialShaderBufferId);
        }
        else
        {
            LOG_ERROR << "not meshBuffer" << renderComponent.getParentGameObject().GetName()
                      << ", meshId: " << mesh.GetGpuObjectId();
            continue;
        }

        const auto& perMeshUpdateBuffer = renderComponent.GetPerObjectUpdateBuffer(mesh.GetGpuObjectId());
        if (perMeshUpdateBuffer)
        {
            context_.graphicsApi_.BindShaderBuffer(*perMeshUpdateBuffer);
        }
        else
        {
            LOG_ERROR << "not perMeshUpdateBuffer " << renderComponent.getParentGameObject().GetName()
                      << ", meshId: " << mesh.GetGpuObjectId();
            continue;
        }

        const auto& perMeshConstantBuffer = renderComponent.GetPerObjectConstantsBuffer(mesh.GetGpuObjectId());
        if (perMeshConstantBuffer)
        {
            context_.graphicsApi_.BindShaderBuffer(*perMeshConstantBuffer);
        }
        else
        {
            LOG_ERROR << "not perMeshConstantBuffer " << renderComponent.getParentGameObject().GetName()
                      << ", meshId: " << mesh.GetGpuObjectId();
            continue;
        }

        if (not materialData)
        {
            LOG_WARN << "Something goes wrong, material is empty. Model: " << model.GetFile().GetFilename()
                     << ", meshId: " << mesh.GetGpuObjectId();
            continue;
        }

        renderMesh(mesh, *materialData);
    }
}

void EntityRenderer::renderMesh(const Mesh& mesh, const Material& material)
{
    ++renderedMeshes_;

    bindMaterial(material);
    context_.graphicsApi_.RenderMesh(*mesh.GetGraphicsObjectId());
    unBindMaterial(material);
}

const std::pair<GraphicsApi::ID, const Material*> EntityRenderer::getMaterial(
    const Components::RendererComponent& renderComponent, const Mesh& mesh)
{
    std::pair<GraphicsApi::ID, const Material*> result{mesh.GetMaterialShaderBufferId(), &mesh.GetMaterial()};

    const auto& customMaterials = renderComponent.GetCustomMaterials();
    if (auto iter = customMaterials.find(mesh.GetGpuObjectId()); iter != customMaterials.end())
    {
        const auto& customMaterialData = iter->second;
        return {customMaterialData.GetBufferId(), &customMaterialData.material};
    }

    return {mesh.GetMaterialShaderBufferId(), &mesh.GetMaterial()};
}

void EntityRenderer::bindMaterial(const Material& material) const
{
    // ===== Culling =====
    if (material.flags & MAT_DOUBLE_SIDED || (material.flags & MAT_FOLIAGE))
    {
        context_.graphicsApi_.DisableCulling();
    }
    else
    {
        context_.graphicsApi_.EnableCulling();
    }

    // ===== Bind textures =====
    const auto& config = EngineConf.renderer.textures;

    bindMaterialTexture(0, material.baseColorTexture, config.useDiffuse);
    bindMaterialTexture(1, material.normalTexture, config.useNormal);
    bindMaterialTexture(2, material.roughnessTexture, config.useRoughness);
    bindMaterialTexture(3, material.metallicTexture, config.useMetallic);
    bindMaterialTexture(4, material.occlusionTexture, config.useAmientOcclusion);
    bindMaterialTexture(5, material.opacityTexture, config.useOpacity);
    bindMaterialTexture(6, material.displacementTexture, config.useDisplacement);
}

void EntityRenderer::unBindMaterial(const Material& material) const
{
    context_.graphicsApi_.EnableCulling();
}

void EntityRenderer::bindMaterialTexture(uint32 location, GeneralTexture* texture, bool enabled) const
{
    if (enabled and texture and texture->GetGraphicsObjectId())
    {
        context_.graphicsApi_.ActiveTexture(location, *texture->GetGraphicsObjectId());
    }
}
void EntityRenderer::unSubscribe(const Components::IComponent& component)
{
    const auto& gameObject = component.getParentGameObject();

    std::lock_guard<std::mutex> lk(subscriberMutex_);
    auto iter = std::find_if(subscribes_.begin(), subscribes_.end(),
                             [id = gameObject.GetId()](const auto& sub) { return sub.gameObject->GetId() == id; });

    if (iter != subscribes_.end())
    {
        auto& components = iter->renderComponents;

        auto componentIter = std::find(components.begin(), components.end(), &component);
        if (componentIter != components.end())
        {
            components.erase(componentIter);
        }

        if (components.empty())
        {
            subscribes_.erase(iter);
        }
    }
}
}  // namespace GameEngine
