#include "GameObject.h"

#include <Math/GLM/GLMUtils.h>
#include <Logger/Log.h>
#include <Serialization/TreeNode.h>
#include <Containers/IdPool.h>

#include <algorithm>
#include <functional>

#include "GameEngine/Components/ComponentController.h"
#include "GameEngine/Components/ComponentFactory.h"
#include "GameEngine/Components/FunctionType.h"
#include "GameEngine/Components/IComponent.h"
#include "GameEngine/Objects/Layer.h"
#include "GameEngine/Scene/SceneEvents.h"
namespace GameEngine
{
GameObject::GameObject(const std::string& name, Components::ComponentController& componentController,
                       Components::ComponentFactory& componentFactory, Utils::IdPool& idPool,
                       const std::optional<uint32>& maybeId)
    : idPool_{idPool}
    , parent_(nullptr)
    , name_(name)
    , tag_()
    , layers(static_cast<uint32_t>(Layer::Default))
    , isStarted{false}
    , isAwakened{false}
    , id_(idPool.getId(maybeId))
    , componentFactory_(componentFactory)
    , componentController_(componentController)
{
    localTransfromSubscribtion_ = localTransform_.SubscribeOnChange([this](const auto&) { CalculateWorldTransform(); });
}

GameObject::GameObject(const std::string& name, Components::ComponentController& componentController,
                       Components::ComponentFactory& componentFactory, Utils::IdPool& idPool, GameObjects&& children,
                       const std::optional<uint32>& maybeId)

    : idPool_{idPool}
    , parent_(nullptr)
    , name_(name)
    , tag_()
    , layers(static_cast<uint32_t>(Layer::Default))
    , children_(std::move(children))
    , isStarted{false}
    , isAwakened{false}
    , id_(idPool.getId(maybeId))
    , componentFactory_(componentFactory)
    , componentController_(componentController)
{
    for (auto& child : children)
    {
        child->SetParent(this);
    }

    localTransfromSubscribtion_ = localTransform_.SubscribeOnChange([this](const auto&) { CalculateWorldTransform(); });
}
GameObject::~GameObject()
{
    LOG_DEBUG << "~GameObject: " << id_ << ". Name: " << name_;

    RemoveAllChildren();

    if (parent_ and parentIdTransfromSubscribtion_)
        parent_->UnsubscribeOnWorldTransfromChange(*parentIdTransfromSubscribtion_);

    if (localTransfromSubscribtion_)
        localTransform_.UnsubscribeOnChange(*localTransfromSubscribtion_);

    if (isStartedSub)
        componentController_.UnRegisterFunction(id_, Components::FunctionType::OnStart, *isStartedSub);
    if (isAwakenedSub)
        componentController_.UnRegisterFunction(id_, Components::FunctionType::Awake, *isAwakenedSub);

    idPool_.releaseId(id_);
}
Components::IComponent* GameObject::AddComponent(const TreeNode& node)
{
    auto component = componentFactory_.Create(node, *this);
    if (component)
    {
        auto ptr = component.get();
        ptr->ReqisterFunctions();
        components_[component->GetTypeId()].push_back(std::move(component));
        CallComponentFunctionsIfNeeded(*ptr);
        return ptr;
    }
    else
    {
        LOG_WARN << "Component creation error. " << node;
    }
    return nullptr;
}

void GameObject::RemoveComponent(Components::ComponentTypeID type)
{
    auto iter = components_.find(type);
    if (iter != components_.end())
    {
        for (auto& component : iter->second)
        {
            component->CleanUp();
            component->Deregister();
        }
        components_.erase(iter);
    }
}

void GameObject::RemoveAllComponents()
{
    for (auto& [_, vectorOfcomponent] : components_)
    {
        for (auto& component : vectorOfcomponent)
        {
            component->CleanUp();
            component->Deregister();
        }
    }
    components_.clear();
}

void GameObject::AddChild(std::unique_ptr<GameObject> object)
{
    object->SetParent(this);
    children_.push_back(std::move(object));
}

void GameObject::CallComponentFunctionsIfNeeded(Components::IComponent& component)
{
    auto callComponentFunction = [&](Components::FunctionType type)
    {
        if (auto functionId = component.getRegisteredFunctionId(type))
        {
            componentController_.callComponentFunction(id_, type, *functionId);
        }
    };
    if (isAwakened)
    {
        callComponentFunction(Components::FunctionType::Awake);
        callComponentFunction(Components::FunctionType::LateAwake);
    }
    if (isStarted)
    {
        callComponentFunction(Components::FunctionType::OnStart);
        callComponentFunction(Components::FunctionType::PostStart);
    }
}

std::vector<IdType> GameObject::RemoveChild(GameObject& gameObject)
{
    return RemoveChild(gameObject.GetId());
}

std::vector<IdType> GameObject::RemoveChild(IdType id)
{
    std::vector<IdType> removedObjects;

    auto iter =
        std::find_if(children_.begin(), children_.end(), [id](const auto& gameObject) { return id == gameObject->GetId(); });

    if (iter != children_.end())
    {
        auto& child = **iter;

        // rekurencyjna lambda: usuwa wszystkie dzieci + komponenty w poddrzewie
        auto removeAll = [&](auto&& self, GameObject& gameObject) -> void
        {
            for (auto& subChild : gameObject.children_)
            {
                if (subChild)
                {
                    self(self, *subChild);  // rekurencja w glab
                    removedObjects.push_back(subChild->GetId());
                }
            }

            gameObject.children_.clear();
            gameObject.RemoveAllComponents();
        };

        removeAll(removeAll, child);
        removedObjects.push_back(iter->get()->GetId());
        children_.erase(iter);
        return removedObjects;
    }

    // Jesli nie znaleziono - sprobuj w poddrzewie
    for (auto& child : children_)
    {
        if (!child)
            continue;

        auto result = child->RemoveChild(id);
        if (!result.empty())
        {
            removedObjects.insert(removedObjects.end(), result.begin(), result.end());
            return removedObjects;
        }
    }

    return removedObjects;
}

void GameObject::SetParent(GameObject* parent)
{
    if (parent)
    {
        parent_ = parent;
        CalculateWorldTransform();

        parentIdTransfromSubscribtion_ =
            parent->SubscribeOnWorldTransfomChange([this](const auto&) { CalculateWorldTransform(); });
    }
    else
    {
        if (parent_ and parentIdTransfromSubscribtion_)
        {
            LOG_DEBUG << "UnsubscribeOnWorldTransfromChange object name=" << name_;
            parent_->UnsubscribeOnWorldTransfromChange(*parentIdTransfromSubscribtion_);
            parent_                        = nullptr;
            parentIdTransfromSubscribtion_ = std::nullopt;
        }
    }
}

GameObject* GameObject::GetParent() const
{
    return parent_;
}
void GameObject::RemoveAllChildren()
{
    auto cleanAndRemoveAllChildren = [](auto&& self, GameObject& go) -> void
    {
        LOG_DEBUG << "Removing all children of " << go;
        for (auto& child : go.GetChildren())
        {
            self(self, *child);
        }

        go.RemoveAllComponents();
        go.children_.clear();
    };

    LOG_DEBUG << "RemoveAllChildren() of " << *this;
    cleanAndRemoveAllChildren(cleanAndRemoveAllChildren, *this);
}
GameObject* GameObject::GetChild(IdType id) const
{
    auto iter = std::find_if(children_.begin(), children_.end(), [id](const auto& object) { return object->GetId() == id; });

    if (iter != children_.end())
    {
        return iter->get();
    }

    for (const auto& child : children_)
    {
        auto result = child->GetChild(id);

        if (result)
            return result;
    }
    return nullptr;
}

void GameObject::RemoveParent()
{
    ChangeParent(getRootGameObject());
}

void GameObject::ChangeParent(GameObject& newParent)
{
    if (not parent_)
    {
        LOG_ERROR << "Root gameObject can not be moved";
        return;
    }

    auto worldPosition = GetWorldTransform().GetPosition();
    auto worldRotation = GetWorldTransform().GetRotation();
    auto worldScale    = GetWorldTransform().GetScale();

    auto freeGameObject = parent_->MoveChild(GetId());

    if (freeGameObject)
    {
        auto go = freeGameObject.get();
        newParent.MoveChild(std::move(freeGameObject));
        go->SetWorldPosition(worldPosition);
        go->SetWorldRotation(worldRotation);
        go->SetWorldScale(worldScale);
    }
}

void GameObject::MoveChild(std::unique_ptr<GameObject> object)
{
    object->SetParent(this);
    children_.push_back(std::move(object));
}

std::unique_ptr<GameObject> GameObject::MoveChild(IdType id)
{
    auto iter = std::find_if(children_.begin(), children_.end(), [id](const auto& object) { return object->GetId() == id; });

    if (iter != children_.end())
    {
        auto result = std::move(*iter);
        result->SetParent(nullptr);
        children_.erase(iter);
        return result;
    }

    for (const auto& child : children_)
    {
        auto result = child->MoveChild(id);

        if (result)
            return result;
    }

    return nullptr;
}

GameObject* GameObject::GetChild(const std::string& name) const
{
    auto iter =
        std::find_if(children_.begin(), children_.end(), [&name](const auto& object) { return object->GetName() == name; });

    if (iter != children_.end())
    {
        return iter->get();
    }

    for (const auto& child : children_)
    {
        auto result = child->GetChild(name);

        if (result)
            return result;
    }
    return nullptr;
}

Components::IComponent* GameObject::GetComponent(Components::ComponentTypeID type)
{
    auto iter = components_.find(type);

    if (iter == components_.end() or iter->second.empty())
        return nullptr;

    return iter->second[0].get();
}

const common::Transform& GameObject::GetLocalTransform() const
{
    return localTransform_;
}

const common::Transform& GameObject::GetWorldTransform() const
{
    return worldTransform_;
}

void GameObject::TakeWorldTransfromSnapshot()
{
    worldTransform_.TakeSnapShoot();
}

uint32 GameObject::SubscribeOnWorldTransfomChange(std::function<void(const common::Transform&)> f)
{
    return worldTransform_.SubscribeOnChange(f);
}

void GameObject::SetLocalPosition(const vec3& pos)
{
    localTransform_.SetPosition(pos);
}
void GameObject::SetLocalRotation(const Rotation& rot)
{
    localTransform_.SetRotation(rot);
}
void GameObject::SetLocalScale(const vec3& scale)
{
    localTransform_.SetScale(scale);
}
void GameObject::SetLocalMatrix(const mat4& m)
{
    localTransform_.SetMatrix(m);
}
void GameObject::SetLocalPositionRotation(const vec3& pos, const Rotation& rot)
{
    localTransform_.SetPositionAndRotation(pos, rot);
}
void GameObject::SetLocalPositionRotationScale(const vec3& pos, const Rotation& rot, const vec3& scale)
{
    localTransform_.SetPositionAndRotationAndScale(pos, rot, scale);
}

uint32 GameObject::SubscribeOnLocalTransfomChange(std::function<void(const common::Transform&)> f)
{
    return localTransform_.SubscribeOnChange(f);
}

void GameObject::UnsubscribeOnLocalTransfromChange(uint32 id)
{
    localTransform_.UnsubscribeOnChange(id);
}

void GameObject::UnsubscribeOnWorldTransfromChange(uint32 id)
{
    worldTransform_.UnsubscribeOnChange(id);
}

void GameObject::SetWorldPosition(const vec3& worldPosition)
{
    localTransform_.SetPosition(ConvertWorldToLocalPosition(worldPosition));
}

void GameObject::SetWorldRotation(const Rotation& rotation)
{
    localTransform_.SetRotation(ConvertWorldToLocalRotation(rotation.value_));
}

void GameObject::SetWorldScale(const vec3& worldScale)
{
    localTransform_.SetScale(ConvertWorldToLocalScale(worldScale));
}

void GameObject::SetWorldMatrix(const mat4& worldMatrix)
{
    localTransform_.SetMatrix(ConvertWorldToLocalMatrix(worldMatrix));
}

void GameObject::SetWorldPositionRotation(const vec3& position, const Rotation& rotation)
{
    auto localPosition = ConvertWorldToLocalPosition(position);
    auto localRotation = ConvertWorldToLocalRotation(rotation.value_);

    localTransform_.SetPositionAndRotation(localPosition, localRotation);
}

void GameObject::SetWorldPositionRotationScale(const vec3& position, const Rotation& rotation, const vec3& scale)
{
    auto localPosition = ConvertWorldToLocalPosition(position);
    auto localRotation = ConvertWorldToLocalRotation(rotation.value_);
    auto localScale    = ConvertWorldToLocalScale(scale);

    localTransform_.SetPositionAndRotationAndScale(localPosition, localRotation, localScale);
}

GameObject& GameObject::getRootGameObject()
{
    GameObject* go = GetParent();
    while (go->GetParent() != nullptr)
    {
        go = go->GetParent();
    }
    LOG_DEBUG << go->GetName();
    return *go;
}

void GameObject::CalculateWorldTransform()
{
    if (parent_)
    {
        auto position = parent_->GetWorldTransform().GetRotation().value_ * localTransform_.GetPosition();
        position      = position + parent_->GetWorldTransform().GetPosition();

        auto rotation = parent_->GetWorldTransform().GetRotation().value_ * localTransform_.GetRotation().value_;
        auto scale    = parent_->GetWorldTransform().GetScale() * localTransform_.GetScale();

        worldTransform_.SetPositionAndRotationAndScale(position, rotation, scale);
    }
    else
    {
        worldTransform_.SetPositionAndRotationAndScale(localTransform_.GetPosition(), localTransform_.GetRotation(),
                                                       localTransform_.GetScale());
    }
}
vec3 GameObject::ConvertWorldToLocalPosition(const vec3& worldPosition)
{
    if (parent_)
    {
        return glm::inverse(parent_->GetWorldTransform().GetRotation().value_) *
               (worldPosition - parent_->GetWorldTransform().GetPosition());
    }

    return worldPosition;
}
vec3 GameObject::ConvertWorldToLocalScale(const vec3& worldScale)
{
    if (parent_)
    {
        return worldScale / parent_->GetWorldTransform().GetScale();
    }

    return worldScale;
}

mat4 GameObject::ConvertWorldToLocalMatrix(const mat4& mat)
{
    if (parent_)
    {
        return glm::inverse(parent_->GetWorldTransform().CalculateCurrentMatrix()) * mat;
    }
    return mat;
}
Quaternion GameObject::ConvertWorldToLocalRotation(const Quaternion& rotatnion)
{
    if (parent_)
    {
        return glm::inverse(parent_->GetWorldTransform().GetRotation().value_) * rotatnion;
    }

    return rotatnion;
}
void GameObject::RemoveComponent(const Components::IComponent& component)
{
    const auto& typeId = component.GetTypeId();
    auto it            = components_.find(typeId);
    if (it == components_.end())
        return;

    auto& vec = it->second;
    auto iter = std::find_if(vec.begin(), vec.end(), [&component](const auto& ptr) { return ptr.get() == &component; });

    if (iter != vec.end())
    {
        (*iter)->CleanUp();
        vec.erase(iter);
    }

    if (vec.empty())
        components_.erase(typeId);
}
void GameObject::SetLocalTransform(const common::Transform& transfrom)
{
    localTransform_ = transfrom;
    CalculateWorldTransform();
}
uint32 GameObject::SubscribeOnWorldTransfomSnapshot(std::function<void(const common::TransformContext&)> callback)
{
    return worldTransform_.SubscribeOnSnapshot(callback);
}
void GameObject::UnsubscribeOnWorldTransfromSnapsot(uint32 id)
{
    worldTransform_.UnsubscribeOnSnapshot(id);
}
void GameObject::Awake()
{
    isAwakened = true;

    isStartedSub = componentController_.RegisterFunction(id_, Components::NULL_COMPONENT_TYPE, Components::FunctionType::OnStart,
                                                         [this]() { isStarted = true; });
}
const std::string& GameObject::GetTag() const
{
    return tag_;
}
void GameObject::SetTag(const std::string& tag)
{
    tag_ = tag;
}
void GameObject::SetLayer(uint32 layerMask)
{
    layers = layerMask;
}
void GameObject::AppendLayer(Layer layer)
{
    layers |= static_cast<uint32_t>(layer);
}
const uint32_t GameObject::GetLayers() const
{
    return layers;
}
bool GameObject::IsLayer(Layer layer) const
{
    return (layers & static_cast<uint32_t>(layer)) != 0;
}
void GameObject::RemoveLayer(Layer layer)
{
    layers &= ~static_cast<uint32_t>(layer);
}
Components::IComponent* GameObject::AddClonedComponent(const Components::IComponent* component)
{
    if (not component)
        return nullptr;

    TreeNode tmpNode(component->GetTypeName());
    component->writeToNode(tmpNode);
    return AddComponent(tmpNode);
}
}  // namespace GameEngine
