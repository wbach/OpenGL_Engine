#include "SkyBoxRenderer.h"

#include <GraphicsApi/ShaderProgramType.h>
#include <Logger/Log.h>
#include <Math/GLM/GLMUtils.h>

#include "GameEngine/Components/Renderer/SkyBox/SkyBoxComponent.h"
#include "GameEngine/Engine/Configuration.h"
#include "GameEngine/Renderers/Projection/IProjection.h"
#include "GameEngine/Renderers/RendererContext.h"
#include "GameEngine/Resources/Models/Model.h"
#include "GameEngine/Resources/ShaderBuffers/PerObjectUpdate.h"
#include "GameEngine/Resources/ShaderBuffers/ShaderBuffersBindLocations.h"
#include "GameEngine/Resources/Textures/Texture.h"
#include "GameEngine/Scene/Scene.hpp"

namespace GameEngine
{
SkyBoxRenderer::SkyBoxRenderer(RendererContext& context)
    : context_(context)
    , rotationSpeed_(1.f)
    , rotation_(0.f)
    , scale_(150.f)
{
    viewDistanceChangeSubscription_ = EngineConf.renderer.viewDistance.subscribeForChange([this]() { calculateBoxScale(); });
}

SkyBoxRenderer::~SkyBoxRenderer()
{
    cleanUp();
    EngineConf.renderer.viewDistance.unsubscribe(viewDistanceChangeSubscription_);
}

void SkyBoxRenderer::init()
{
    if (not perObjectUpdateId_)
    {
        perObjectUpdateId_ = context_.graphicsApi_.CreateShaderBuffer(PER_OBJECT_UPDATE_BIND_LOCATION, sizeof(PerObjectUpdate),
                                                                      GraphicsApi::DrawFlag::Dynamic);
    }
    if (not perMeshObjectId_)
    {
        perMeshObjectId_ = context_.graphicsApi_.CreateShaderBuffer(
            PER_MESH_OBJECT_BIND_LOCATION, sizeof(SkyBoxRenderer::PerMeshObject), GraphicsApi::DrawFlag::Dynamic);
        perMeshObject_.blendFactor_ = 1.f;
    }
}

void SkyBoxRenderer::cleanUp()
{
    if (perObjectUpdateId_)
    {
        context_.graphicsApi_.DeleteShaderBuffer(*perObjectUpdateId_);
        perObjectUpdateId_ = std::nullopt;
    }
    if (perMeshObjectId_)
    {
        context_.graphicsApi_.DeleteShaderBuffer(*perMeshObjectId_);
        perMeshObjectId_ = std::nullopt;
    }
}

void SkyBoxRenderer::prepareToRendering()
{
    updateBuffer();
    prepareShaderBeforeFrameRender();
}

void SkyBoxRenderer::updateBuffer()
{
    rotation_.y += Core::Time::Sec(context_.time_.deltaTime) * rotationSpeed_;

    auto position = context_.scene_ ? context_.camera_->GetPosition() : vec3(0);

    perObjectUpdateBuffer_.TransformationMatrix =
        context_.graphicsApi_.PrepareMatrixToLoad(Utils::CreateTransformationMatrix(position, DegreesVec3(rotation_), scale_));

    context_.graphicsApi_.UpdateShaderBuffer(*perObjectUpdateId_, &perObjectUpdateBuffer_);
    context_.graphicsApi_.BindShaderBuffer(*perObjectUpdateId_);
}

void SkyBoxRenderer::calculateBoxScale()
{
    if (not context_.camera_)
    {
        LOG_ERROR << "Camera not set";
        return;
    }
    scale_ = vec3(context_.camera_->GetProjection().GetViewDistance() * sqrtf(3) / 3.f);
}

void SkyBoxRenderer::unSubscribeAll()
{
    std::lock_guard<std::mutex> lk(subscriberMutex_);
    subscribes_.clear();
}

void SkyBoxRenderer::render()
{
    if (subscribes_.empty())
        return;

    // max size : skybox width <= (2 * sqrt(3) / 3)
    calculateBoxScale();

    prepareToRendering();

    std::lock_guard<std::mutex> lk(subscriberMutex_);
    for (const auto& subscriber : subscribes_)
    {
        RenderSkyBoxModel(subscriber.second);
    }
}

void SkyBoxRenderer::prepareShaderBeforeFrameRender()
{
    perMeshObject_.blendFactor_ = context_.scene_ ? context_.scene_->GetDayNightCycle().GetDayNightBlendFactor() : 1.f;
    context_.graphicsApi_.UpdateShaderBuffer(*perMeshObjectId_, &perMeshObject_);
    context_.graphicsApi_.BindShaderBuffer(*perMeshObjectId_);
}

void SkyBoxRenderer::RenderSkyBoxModel(const SkyBoxSubscriber& sub)
{
    const auto& meshes = sub.model_.GetMeshes();

    BindTextures(sub);

    for (const auto& mesh : meshes)
    {
        RenderSkyBoxMesh(mesh);
    }
}

void SkyBoxRenderer::subscribe(GameObject& gameObject)
{
    std::lock_guard<std::mutex> lk(subscriberMutex_);
    if (subscribes_.find(gameObject.GetId()) != subscribes_.end())
        return;

    auto component = gameObject.GetComponent<Components::SkyBoxComponent>();

    if (component)
    {
        subscribes_.insert(
            {gameObject.GetId(), {*component->GetModel(), component->GetDayTexture(), component->GetNightTexture()}});
    }
}

void SkyBoxRenderer::unSubscribe(const GameObject& gameObject)
{
    std::lock_guard<std::mutex> lk(subscriberMutex_);
    auto iter = subscribes_.find(gameObject.GetId());

    if (iter != subscribes_.end())
    {
        subscribes_.erase(iter);
    }
}

void SkyBoxRenderer::unSubscribe(const Components::IComponent& component)
{
    static const auto componentTypeId = Components::GetComponentType<Components::SkyBoxComponent>().id;
    if (component.GetTypeId() != componentTypeId)
        return;

    std::lock_guard<std::mutex> lk(subscriberMutex_);
    auto iter = subscribes_.find(component.getParentGameObject().GetId());

    if (iter != subscribes_.end())
    {
        subscribes_.erase(iter);
    }
}

void SkyBoxRenderer::BindTextures(const SkyBoxSubscriber& sub) const
{
    if (sub.dayTexture_)
    {
        BindCubeMapTexture(*sub.dayTexture_, 0);
    }
    if (sub.nightTexture_)
    {
        BindCubeMapTexture(*sub.nightTexture_, 1);
    }
}

void SkyBoxRenderer::BindCubeMapTexture(const Texture& texture, uint32 id) const
{
    if (texture.GetGraphicsObjectId())
        context_.graphicsApi_.ActiveTexture(id, *texture.GetGraphicsObjectId());
}

void SkyBoxRenderer::RenderSkyBoxMesh(const Mesh& mesh) const
{
    if (not mesh.GetGraphicsObjectId())
        return;

    context_.graphicsApi_.RenderMesh(*mesh.GetGraphicsObjectId());
}
}  // namespace GameEngine
