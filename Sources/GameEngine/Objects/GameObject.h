#pragma once
#include <Common/Transform.h>
#include <Math/Rotation.h>
#include <Types.h>

#include <functional>
#include <memory>
#include <string>

#include "GameEngine/Components/ComponentCore.h"
#include "GameEngine/Components/ComponentFactory.h"
#include "GameEngine/Scene/SceneEvents.h"
#include "Layer.h"
namespace Utils
{
class IdPool;
}

namespace GameEngine
{
class GameObject;
using GameObjects = std::vector<std::unique_ptr<GameObject>>;

class Scene;
class SceneReader;

namespace Components
{
class IComponent;
class ComponentController;
}  // namespace Components

class GameObject
{
public:
    using ComponentsContainer =
        std::unordered_map<Components::ComponentTypeID, std::vector<std::unique_ptr<Components::IComponent>>>;

    GameObject(const std::string&, Components::ComponentController&, Components::ComponentFactory&, Utils::IdPool&,
               const std::optional<uint32>& = std::nullopt);

    GameObject(const std::string&, Components::ComponentController&, Components::ComponentFactory&, Utils::IdPool&, GameObjects&&,
               const std::optional<uint32>& = std::nullopt);

    GameObject(const GameObject&) = delete;
    GameObject(GameObject&&)      = delete;
    virtual ~GameObject();

    void Awake();

    GameObject* GetParent() const;
    GameObject* GetChild(IdType) const;

    // return first child with name
    GameObject* GetChild(const std::string&) const;
    inline const GameObjects& GetChildren() const;

    inline IdType GetId() const;
    inline void SetName(const std::string&);
    inline const std::string& GetName() const;

    void SetTag(const std::string&);
    const std::string& GetTag() const;

    void SetLayer(uint32);
    void AppendLayer(Layer);
    const uint32_t GetLayers() const;
    bool IsLayer(Layer) const;
    void RemoveLayer(Layer);

    template <class T, typename... Args>
    T& AddComponent(Args&&...);

    Components::IComponent* AddComponent(const TreeNode&);
    Components::IComponent* AddClonedComponent(const Components::IComponent*);

    template <class T>
    T* GetComponent();
    template <class T>
    const T* GetComponent() const;

    template <class T>
    T* GetComponent(const std::string&);
    template <class T>
    const T* GetComponent(const std::string&) const;

    template <class T>
    bool HasComponent() const;

    template <class T>
    std::vector<T*> GetComponents();
    template <class T>
    std::vector<T*> GetComponents() const;

    Components::IComponent* GetComponent(Components::ComponentTypeID);

    template <class T>
    T* GetComponentInChild();

    template <class T>
    bool HasComponentInChild() const;

    template <class T>
    void RemoveComponent();
    void RemoveComponent(const Components::IComponent&);
    void RemoveComponent(Components::ComponentTypeID);
    void RemoveAllComponents();

    inline const ComponentsContainer& GetComponents() const;

    void SetLocalTransform(const common::Transform&);
    const common::Transform& GetLocalTransform() const;
    const common::Transform& GetWorldTransform() const;

    void SetLocalPosition(const vec3&);
    void SetLocalRotation(const Rotation&);
    void SetLocalScale(const vec3&);
    void SetLocalMatrix(const mat4&);
    void SetLocalPositionRotation(const vec3&, const Rotation&);
    void SetLocalPositionRotationScale(const vec3&, const Rotation&, const vec3&);

    uint32 SubscribeOnLocalTransfomChange(std::function<void(const common::Transform&)>);
    void UnsubscribeOnLocalTransfromChange(uint32);

    void SetWorldPosition(const vec3&);
    void SetWorldRotation(const Rotation&);
    void SetWorldScale(const vec3&);
    void SetWorldMatrix(const mat4&);
    void SetWorldPositionRotation(const vec3&, const Rotation&);
    void SetWorldPositionRotationScale(const vec3&, const Rotation&, const vec3&);

    void TakeWorldTransfromSnapshot();

    uint32 SubscribeOnWorldTransfomChange(std::function<void(const common::Transform&)>);
    void UnsubscribeOnWorldTransfromChange(uint32);

    uint32 SubscribeOnWorldTransfomSnapshot(std::function<void(const common::TransformContext&)>);
    void UnsubscribeOnWorldTransfromSnapsot(uint32);

private:
    GameObject& getRootGameObject();
    void CalculateWorldTransform();
    vec3 ConvertWorldToLocalPosition(const vec3&);
    vec3 ConvertWorldToLocalScale(const vec3&);
    mat4 ConvertWorldToLocalMatrix(const mat4&);
    Quaternion ConvertWorldToLocalRotation(const Quaternion&);
    void CallComponentFunctionsIfNeeded(Components::IComponent&);

protected:
    Utils::IdPool& idPool_;
    common::Transform localTransform_;
    common::Transform worldTransform_;
    GameObject* parent_;
    std::string name_;
    std::string tag_;
    uint32_t layers;
    ComponentsContainer components_;
    std::optional<uint32> parentIdTransfromSubscribtion_;
    std::optional<uint32> localTransfromSubscribtion_;
    GameObjects children_;
    bool isStarted;
    bool isAwakened;
    std::optional<IdType> isStartedSub;
    std::optional<IdType> isAwakenedSub;

private:
    IdType id_;
    Components::ComponentFactory& componentFactory_;
    Components::ComponentController& componentController_;

private:
    void AddChild(std::unique_ptr<GameObject>);
    void MoveChild(std::unique_ptr<GameObject>);
    std::unique_ptr<GameObject> MoveChild(IdType);

    void SetParent(GameObject*);
    void ChangeParent(GameObject&);
    void RemoveParent();

    std::vector<IdType> RemoveChild(IdType);
    std::vector<IdType> RemoveChild(GameObject&);
    void RemoveAllChildren();

    friend class Scene;
    friend class SceneReader;
};

inline const std::string& GameObject::GetName() const
{
    return name_;
}
inline void GameObject::SetName(const std::string& name)
{
    name_ = name;
}
inline const GameObjects& GameObject::GetChildren() const
{
    return children_;
}
IdType GameObject::GetId() const
{
    return id_;
}

template <class T>
inline T* GameObject::GetComponent()
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return nullptr;

    return static_cast<T*>(it->second[0].get());
}

template <class T>
inline const T* GameObject::GetComponent() const
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return nullptr;

    return static_cast<T*>(it->second[0].get());
}

template <class T>
inline T* GameObject::GetComponent(const std::string& tag)
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return nullptr;

    auto& typedComponents = it->second;

    auto typedComponentIter = std::find_if(typedComponents.begin(), typedComponents.end(),
                                           [&tag](const auto& component) { return component->GetTag() == tag; });
    if (typedComponentIter != typedComponents.end())
    {
        return static_cast<T*>(typedComponentIter->get());
    }

    return nullptr;
}

template <class T>
inline const T* GameObject::GetComponent(const std::string& tag) const
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return nullptr;

    const auto& typedComponents = it->second;
    auto typedComponentIter     = std::find_if(typedComponents.begin(), typedComponents.end(),
                                               [&tag](const auto& component) { return component->GetTag() == tag; });
    if (typedComponentIter != typedComponents.end())
    {
        return static_cast<T*>(typedComponentIter->get());
    }

    return nullptr;
}

template <class T>
std::vector<T*> GameObject::GetComponents()
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return {};

    std::vector<T*> result;
    result.reserve(it->second.size());
    for (auto& component : it->second)
    {
        result.push_back(static_cast<T*>(component.get()));
    }
    return result;
}

template <class T>
std::vector<T*> GameObject::GetComponents() const
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    if (it == components_.end() or it->second.empty())
        return {};

    std::vector<T*> result;
    result.reserve(it->second.size());
    for (auto& component : it->second)
    {
        result.push_back(static_cast<T*>(component.get()));
    }
    return result;
}

template <class T>
inline bool GameObject::HasComponent() const
{
    const auto& type = Components::GetComponentType<T>();
    auto it          = components_.find(type.id);

    return (it != components_.end() and not it->second.empty());
}

template <class T>
inline T* GameObject::GetComponentInChild()
{
    for (auto& child : children_)
    {
        if (auto component = child->GetComponent<T>())
        {
            return component;
        }

        if (auto componentFromGrandchild = child->GetComponentInChild<T>())
        {
            return componentFromGrandchild;
        }
    }
    return nullptr;
}

template <class T>
bool GameObject::HasComponentInChild() const
{
    for (auto const& child : children_)
    {
        if (child->GetComponent<T>() or child->HasComponentInChild<T>())
        {
            return true;
        }
    }

    return false;
}
template <class T, typename... Args>
inline T& GameObject::AddComponent(Args&&... args)
{
    auto component = componentFactory_.Create<T>(*this, std::forward<Args>(args)...);
    component->ReqisterFunctions();

    auto ptr         = component.get();
    const auto& type = Components::GetComponentType<T>();
    components_[type.id].push_back(std::move(component));

    CallComponentFunctionsIfNeeded(*ptr);
    return *static_cast<T*>(ptr);
}

template <class T>
void GameObject::RemoveComponent()
{
    const auto& type = Components::GetComponentType<T>();
    if (components_.contains(type.id))
    {
        for (const auto& component : components_.at(type.id))
        {
            component->CleanUp();
            component->Deregister();
        }
        components_.erase(type.id);
    }
}

const GameObject::ComponentsContainer& GameObject::GetComponents() const
{
    return components_;
}

inline std::ostream& operator<<(std::ostream& os, const GameEngine::GameObject::ComponentsContainer& components)
{
    os << "Components(" << components.size() << "){";
    for (const auto& [_, vectorOfcomponent] : components)
    {
        os << "{" << vectorOfcomponent[0]->GetTypeName() << "(" << vectorOfcomponent.size() << ")}";
    }
    os << "}";

    return os;
}

inline std::ostream& operator<<(std::ostream& os, const GameEngine::GameObject& go)
{
    os << "GameObject{name=" << go.GetName() << ", id= " << go.GetId() << "}";
    os << go.GetComponents();
    return os;
}

}  // namespace GameEngine
