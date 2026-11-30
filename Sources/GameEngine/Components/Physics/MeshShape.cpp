#include "MeshShape.h"

#include <Logger/Log.h>
#include <Math/GLM/GLMUtils.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include "GameEngine/Components/CommonReadDef.h"
#include "GameEngine/Components/ComponentController.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Physics/IPhysicsApi.h"
#include "GameEngine/Resources/Models/Mesh.h"
#include "GameEngine/Resources/Models/Model.h"
#include "GameEngine/Resources/ResourceManager.h"

namespace GameEngine
{
namespace Components
{
const std::string MeshShape::name          = "MeshShape";
const std::string CSTR_AUTO_OPTIMIZE_MESH  = "autoOptimize";
const std::string CSTR_MODEL_NORMALIZATION = "modelNormalization";
const std::string CSTR_MESH_OPTIMIZE       = "meshOptimize";

REGISTER_COMPONENT(MeshShape)

MeshShape::MeshShape(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
    , size(1.f)
    , autoOptimization{false}
    , model_(nullptr)
{
}

void MeshShape::CleanUp()
{
    // Render comonent loading model
    CollisionShape::CleanUp();
}
void MeshShape::ReqisterFunctions()
{
    RegisterFunction(FunctionType::Awake, std::bind(&MeshShape::InitShape, this), MakeDependencies<RendererComponent>());
}
void MeshShape::InitShape()
{
    if (not model_)
    {
        auto renderer = thisObject_.GetComponent<RendererComponent>();

        if (not renderer)
            return;

        model_ = renderer->GetModelWrapper().Get(GameEngine::L1);
    }

    if (not model_)
    {
        LOG_ERROR << "Model from RendererComponent also not found return";
        return;
    }

    auto scale = calculateScale(thisObject_.GetWorldTransform().GetScale());
    if (auto modelRawData = model_->getModelRawData())
    {
        collisionShapeId_ = componentContext_.physicsApi_.CreateMeshCollider(positionOffset, modelRawData->positions_,
                                                                             modelRawData->indices_, scale, autoOptimization);
    }
}

void MeshShape::setScale(const vec3& scale)
{
    CollisionShape::setScale(calculateScale(scale));
}
MeshShape& MeshShape::SetModel(Model* model)
{
    model_ = model;
    return *this;
}
MeshShape& MeshShape::SetModel(const File& file)
{
    LoadingParameters loadingParameters{
        .meshOptimize       = meshOptimize ? MeshOptimize::optimized : MeshOptimize::none,
        .modelNormalization = modelNormalization ? ModelNormalization::normalized : ModelNormalization::none};
    modelFile = file;
    model_    = componentContext_.resourceManager_.LoadModel(file, loadingParameters);
    return *this;
}
void MeshShape::autoOptimize()
{
    autoOptimization = true;
}
const Model* MeshShape::GetModel() const
{
    return model_;
}
MeshShape& MeshShape::SetSize(float s)
{
    size = s;
    return *this;
}
vec3 MeshShape::calculateScale(const vec3& scale) const
{
    return size * scale * model_->getNormalizedFactor();
}
void MeshShape::read(const TreeNode& node)
{
    ::Read(node.getChild(CSTR_POSITION_OFFSET), positionOffset);
    ::Read(node.getChild(CSTR_SIZE), size);

    auto filenameNode = node.getChild(CSTR_MODEL_FILE_NAME);
    if (filenameNode)
    {
        std::string modelFileName;
        ::Read(filenameNode->getChild(CSTR_FILE_NAME), modelFileName);
        if (not modelFileName.empty())
        {
            this->modelFile = modelFileName;
            LOG_DEBUG << "Set collider model :" << this->modelFile.GetFilename();
            this->SetModel(this->modelFile);
        }

        auto modelNormalization = filenameNode->getChild(CSTR_MODEL_NORMALIZATION);
        if (modelNormalization)
        {
            this->modelNormalization = Utils::StringToBool(modelNormalization->value_);
        }
        auto meshOptimize = filenameNode->getChild(CSTR_MESH_OPTIMIZE);
        if (meshOptimize)
        {
            this->meshOptimize = Utils::StringToBool(meshOptimize->value_);
        }
    }

    ::Read(node.getChild(CSTR_AUTO_OPTIMIZE_MESH), this->autoOptimization);
    if (this->autoOptimization)
    {
        this->autoOptimize();
    }
}
void MeshShape::write(TreeNode& node) const
{
    ::write(node.addChild(CSTR_POSITION_OFFSET), GetPositionOffset());
    ::write(node.addChild(CSTR_SIZE), GetSize());
    ::write(node.addChild(CSTR_AUTO_OPTIMIZE_MESH), Utils::BoolToString(autoOptimization));
    auto& modelNode = node.addChild(CSTR_MODEL_FILE_NAME);
    ::write(modelNode.addChild(CSTR_FILE_NAME), modelFile.GetDataRelativePath());
    modelNode.addChild(CSTR_MODEL_NORMALIZATION, Utils::BoolToString(modelNormalization));
    modelNode.addChild(CSTR_MESH_OPTIMIZE, Utils::BoolToString(meshOptimize));
}
}  // namespace Components
}  // namespace GameEngine
