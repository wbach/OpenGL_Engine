#include "Scene.hpp"

#include <Containers/Variant.h>
#include <Core/Time/Timer.h>
#include <Input/InputManager.h>
#include <Logger/Log.h>
#include <Threading/IThreadSync.h>
#include <Threading/ThreadSubscriber.h>
#include <Types.h>

#include <algorithm>
#include <memory>
#include <mutex>
#include <utility>

#include "GameEngine/Camera/Camera.h"
#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Components/ComponentFactory.h"
#include "GameEngine/Display/DisplayManager.hpp"
#include "GameEngine/Engine/Configuration.h"
#include "GameEngine/Engine/EngineEvent.h"
#include "GameEngine/Narrative/Dialogs/DialogueManager.h"
#include "GameEngine/Renderers/GUI/DebugOverlay.h"
#include "GameEngine/Renderers/GUI/Manager.h"
#include "GameEngine/Renderers/GUI/Renderer.h"
#include "GameEngine/Renderers/GUI/Window/Window.h"
#include "GameEngine/Renderers/RenderersManager.h"
#include "GameEngine/Resources/IResourceManagerFactory.h"
#include "GameEngine/Resources/ResourceManager.h"
#include "GameEngine/Scene/SceneEvents.h"
#include "XmlSceneStorage.h"

namespace GameEngine
{
Scene::Scene(const std::string& name)
    : objectCount(0)
    , backgroundColor(vec4(0.18f, 0.27f, 0.47f, 1.f))
    , componentFactory_(nullptr)
    , graphicsApi_(nullptr)
    , inputManager_(nullptr)
    , displayManager_(nullptr)
    , renderersManager_(nullptr)
    , physicsApi_(nullptr)
    , name(name)
    , gloabalTime(0.f)
    , dayNightCycle()
    , windParams(GetWindPreset(1))
    , simulatePhysics_(true)
    , start_(false)
{
}

Scene::~Scene()
{
    LOG_DEBUG << "destructor";
    Stop();
    events.clear();

    if (rootGameObject_)
    {
        LOG_DEBUG << "Removing all game objects";
        rootGameObject_->RemoveAllChildren();
        LOG_DEBUG << "All game objects removed";
    }

    componentController_.UnRegisterAll();

    if (guiManager_)
    {
        guiManager_->removeAll();
    }

    if (guiElementFactory_)
    {
        guiElementFactory_.reset();
    }

    if (debugOverlay_)
    {
        debugOverlay_.reset();
    }

    if (console_)
    {
        console_.reset();
    }

    if (componentFactory_)
    {
        componentFactory_.reset();
    }

    if (inputManager_)
    {
        LOG_DEBUG << "inputManager_->UnsubscribeAll()";
        inputManager_->UnsubscribeAll();
    }
    if (renderersManager_)
    {
        LOG_DEBUG << "renderersManager_->UnsubscribeAll()";
        renderersManager_->UnSubscribeAll();
    }

    LOG_DEBUG << "rootGameObject_ reset";
    rootGameObject_.reset();

    LOG_DEBUG << "destructor done";
}

void Scene::InitResources(EngineContext& context)
{
    LOG_DEBUG << name;
    engineContext     = &context;
    graphicsApi_      = &context.GetGraphicsApi();
    inputManager_     = &context.GetInputManager();
    physicsApi_       = &context.GetPhysicsApi();
    displayManager_   = &context.GetDisplayManager();
    renderersManager_ = &context.GetRenderersManager();
    threadSync_       = &context.GetThreadSync();
    timerService_     = &context.GetTimerService();
    addEngineEvent    = [&context](EngineEvent event) { context.AddEngineEvent(event); };

    resourceManager_ = context.GetResourceManagerFactory().create();
    if (not resourceManager_)
    {
        LOG_ERROR << "resourceManager  creation error!";
        return;
    }

    GUI::ElementFactory::EntryParameters guiFactoryParams{*inputManager_, *resourceManager_, renderersManager_->GetGuiRenderer()};
    guiElementFactory_ = std::make_unique<GUI::ElementFactory>(guiFactoryParams);
    guiManager_        = std::make_unique<GUI::Manager>(*inputManager_);
    debugOverlay_      = std::make_unique<DebugOverlay>(context.GetMeasurmentHandler(), *guiManager_, *guiElementFactory_);
    dialogueManager_ =
        std::make_unique<DialogueManager>(context.GetAudioManager(), *timerService_, *inputManager_, *guiElementFactory_,
                                          *guiManager_, context.GetGameState(), tweenManager, gameplayEvents, addEngineEvent);
    navigationManager = std::make_unique<NavigationManager>(context.GetPhysicsApi());

    console_ = std::make_unique<Debug::Console>(*this);

    componentContext_ = std::make_unique<Components::ComponentContext>(
        Components::ComponentContext{.scene_               = *this,
                                     .sceneManager_        = context.GetSceneManager(),
                                     .graphicsApi_         = context.GetGraphicsApi(),
                                     .gpuResourceLoader_   = context.GetGpuResourceLoader(),
                                     .time_                = time_,
                                     .inputManager_        = *inputManager_,
                                     .physicsApi_          = *physicsApi_,
                                     .resourceManager_     = *resourceManager_,
                                     .componentController_ = componentController_,
                                     .renderersManager_    = *renderersManager_,
                                     .guiManager_          = *guiManager_,
                                     .guiElementFactory_   = *guiElementFactory_,
                                     .timerService_        = *timerService_,
                                     .dialogueManager_     = *dialogueManager_,
                                     .tweenManager         = tweenManager,
                                     .audioManager         = context.GetAudioManager(),
                                     .gamestate            = context.GetGameState(),
                                     .navigationManager    = *navigationManager,
                                     .factionManager       = context.GetFactionManager()});
    componentFactory_ = std::make_unique<Components::ComponentFactory>(*componentContext_);

    rootGameObject_ = CreateGameObject("root");
    LOG_DEBUG << "created: " << rootGameObject_;

    graphicsApi_->SetBackgroundColor(backgroundColor);
}

void Scene::Init()
{
    Initialize();
}

void Scene::PostInit()
{
}

void Scene::FullUpdate(const Core::Time::Delta& deltaTime)
{
    if (inputManager_)
    {
        inputManager_->ProcessKeysEvents();
    }

    if (guiManager_)
    {
        guiManager_->update(deltaTime);
    }

    if (debugOverlay_)
    {
        debugOverlay_->Update();
    }
    if (displayManager_)
    {
        time_.deltaTime = deltaTime;
    }
    if (console_)
    {
        console_->ExecuteCommands();
    }

    if (start_.load())
    {
        Update(deltaTime);
        dayNightCycle.Update(deltaTime);
        componentController_.Update();

        auto events = gameplayEvents.PopAll();
        for (auto& event : events)
            componentController_.HandleGameplayEvent(event);
    }

    tweenManager.Update(deltaTime);

    if (dialogueManager_)
    {
        dialogueManager_->processEvents();
    }

    componentController_.AlwaysUpdate();

    ProcessEvents();

    if (navigationManager)
    {
        navigationManager->CaptureWorldState();
        if (not navigationThreadId_)
        {
            navigationManager->Update();
        }
    }
}

void Scene::PostUpdate()
{
    if (start_.load())
    {
        componentController_.PostUpdate();
    }
}

void Scene::Start()
{
    LOG_DEBUG << "Start";
    if (navigationManager)
    {
        navigationManager->Update();
    }

    StartNavigationThread();
    start_.store(true);
    componentController_.OnStart();

    if (physicsApi_)
        physicsApi_->EnableSimulation();

    SendEngineEvent(SceneStartedEvent{});
    LOG_DEBUG << "Started";
}

void Scene::Stop()
{
    LOG_DEBUG << "Stop";
    start_.store(false);
    StopNavigationThread();
    if (physicsApi_)
        physicsApi_->DisableSimulation();
    LOG_DEBUG << "";
}

void Scene::StartNavigationThread()
{
    if (navigationThreadId_ or not threadSync_ or not navigationManager)
    {
        return;
    }

    constexpr uint32 navigationUpdateFps = 10;
    auto id                              = threadSync_->Subscribe(
        [this](const Core::Time::Delta&)
        {
            if (navigationManager)
            {
                navigationManager->Update();
            }
        },
        "Navigation", navigationUpdateFps);

    if (threadSync_->GetSubscriber(id))
    {
        navigationThreadId_ = id;
        LOG_DEBUG << "Navigation thread started at " << navigationUpdateFps << " fps";
    }
}

void Scene::StopNavigationThread()
{
    if (not navigationThreadId_ or not threadSync_)
    {
        return;
    }
    LOG_DEBUG << "";
    threadSync_->Unsubscribe(*navigationThreadId_);
    navigationThreadId_.reset();
    LOG_DEBUG << "Navigation thread stopped";
}

bool Scene::isStarted() const
{
    return start_.load();
}

void Scene::ChangeName(const std::string& name)
{
    this->name = name;
}

std::unique_ptr<GameObject> Scene::CreateGameObject(const std::optional<IdType>& maybeId)
{
    return CreateGameObject("gameObject", maybeId);
}

std::unique_ptr<GameObject> Scene::CreateGameObject(const std::string& name, const std::optional<IdType>& maybeId)
{
    return std::make_unique<GameObject>(name, componentController_, *componentFactory_, gameObjectIdPool_, maybeId);
}

std::unique_ptr<Prefab> Scene::CreatePrefabGameObject(const std::optional<IdType>& maybeId)
{
    return std::make_unique<Prefab>(name, componentController_, *componentFactory_, gameObjectIdPool_, maybeId);
}

std::unique_ptr<Prefab> Scene::CreatePrefabGameObject(const std::string& name, const std::optional<IdType>& maybeId)
{
    return std::make_unique<Prefab>(name, componentController_, *componentFactory_, gameObjectIdPool_, maybeId);
}

void Scene::ProcessEvents()
{
    Events tmpEvents;
    {
        std::lock_guard<std::mutex> lk(eventsMutex);
        tmpEvents = std::move(events);
    }

    for (auto&& event : tmpEvents)
    {
        std::visit(visitor{[&](auto&& e) { ProcessEvent(std::forward<decltype(e)>(e)); }}, std::move(event));
    }
}

void Scene::ProcessEvent(AddGameObjectEvent&& event)
{
    auto parentGameObject = GetGameObject(event.parentGameObject);

    if (not parentGameObject)
    {
        LOG_WARN << "Parent object not exist! Addition aborted! Addition object name:" << event.gameObject->GetName();
        return;
    }
    auto ptr = event.gameObject.get();
    gameObjectsIds_.insert({event.gameObject->GetId(), ptr});
    parentGameObject->AddChild(std::move(event.gameObject));

    auto notifyComponentController = [&](auto&& self, GameObject& gameObject) -> void
    {
        for (auto& subChild : gameObject.children_)
        {
            if (subChild)
            {
                self(self, *subChild);
            }
        }

        gameObject.Awake();
        componentController_.OnObjectCreated(gameObject.GetId());
    };
    notifyComponentController(notifyComponentController, *ptr);

    LOG_DEBUG << "Game object added. Addition object name:" << ptr->GetName();

    auto notifySceneEventSubscribers = [&](auto&& self, uint32 parentId, GameObject* gameObject) -> void
    {
        NotifySceneEventSubscribers(AddGameObjectNotifEvent{.parentGameObject = parentId, .gameObject = gameObject});

        LOG_DEBUG << gameObject->GetName() << " childs " << gameObject->children_.size();

        for (auto& subChild : gameObject->children_)
        {
            if (subChild)
            {
                self(self, gameObject->GetId(), subChild.get());
            }
        }
    };
    notifySceneEventSubscribers(notifySceneEventSubscribers, parentGameObject->GetId(), ptr);
}

void Scene::ProcessEvent(ModifyGameObjectEvent&& event)
{
    auto gameObject = GetGameObject(event.gameObjectId);
    if (not gameObject)
    {
        LOG_WARN << "ModifyGameObjectEvent error. GameObject not found: " << event.gameObjectId;
        return;
    }

    if (event.worldTransform)
    {
        if (event.worldTransform->position)
        {
            gameObject->SetWorldPosition(event.worldTransform->position.value());
        }
        if (event.worldTransform->rotation)
        {
            gameObject->SetWorldRotation(event.worldTransform->rotation.value());
        }
        if (event.worldTransform->scale)
        {
            gameObject->SetWorldScale(event.worldTransform->scale.value());
        }
    }

    if (event.localTransform)
    {
        if (event.localTransform->position)
        {
            gameObject->localTransform_.SetPosition(event.localTransform->position.value());
        }
        if (event.worldTransform->rotation)
        {
            gameObject->localTransform_.SetRotation(event.localTransform->rotation.value());
        }
        if (event.localTransform->scale)
        {
            gameObject->localTransform_.SetScale(event.localTransform->scale.value());
        }
    }

    LOG_DEBUG << "Game object modified. Object name:" << gameObject->GetName();

    NotifySceneEventSubscribers(event);
}

void Scene::ProcessEvent(RemoveGameObjectEvent&& event)
{
    LOG_DEBUG << "RemoveGameObjectEvent id=" << event.gameObjectId;
    auto id = event.gameObjectId;

    if (id == 0)
    {
        LOG_WARN << "Deleting of root object!";
        if (rootGameObject_)
        {
            rootGameObject_.reset(nullptr);
            LOG_WARN << "Root object deleted";
            return;
        }
        LOG_WARN << "RootObject was not set!";
    }

    if (auto gameObject = GetGameObject(id))
    {
        renderersManager_->UnSubscribe(gameObject);
    }

    auto ids = rootGameObject_->RemoveChild(id);
    for (const auto id : ids)
    {
        LOG_DEBUG << "RemoveGameObjectEvent id=" << event.gameObjectId << ", childId= " << id;
        gameObjectsIds_.erase(id);
    }

    NotifySceneEventSubscribers(event);
}
void Scene::ProcessEvent(ClearGameObjectsEvent&& event)
{
    gameObjectIdPool_.clear(1);  // root gameObject stay at id 1
    gameObjectsIds_.clear();

    if (rootGameObject_)
        rootGameObject_->RemoveAllChildren();

    NotifySceneEventSubscribers(event);
}

void Scene::ProcessEvent(ChangeParentEvent&& event)
{
    auto currentGameObject = GetGameObject(event.gameObjectId);
    if (not currentGameObject)
    {
        LOG_WARN << "Change parent error. GameObject not found: " << event.gameObjectId;
        return;
    }

    auto currentParent = currentGameObject->GetParent();
    if (not currentParent)
    {
        LOG_ERROR << "Root gameObject can not be moved";
        return;
    }

    auto newParent = GetGameObject(event.newParentId);
    if (not newParent)
    {
        LOG_WARN << "Change parent error. New parent not found: " << event.newParentId;
        return;
    }

    const auto& currentWorldTransform = currentGameObject->GetWorldTransform();
    auto worldPosition                = currentWorldTransform.GetPosition();
    auto worldRotation                = currentWorldTransform.GetRotation();
    auto worldScale                   = currentWorldTransform.GetScale();

    auto freeGameObject = currentParent->MoveChild(currentGameObject->GetId());

    if (freeGameObject)
    {
        auto go = freeGameObject.get();
        newParent->MoveChild(std::move(freeGameObject));
        go->SetWorldPositionRotationScale(worldPosition, worldRotation, worldScale);
    }

    NotifySceneEventSubscribers(event);
}

IdType Scene::SubscribeForSceneEvent(std::function<void(const SceneNotifEvent&)> func)
{
    std::lock_guard<std::mutex> lk(eventSubscribersMutex);
    auto id = eventSubscribersPool.getId();
    eventSubscribers.insert({id, func});
    return id;
}

void Scene::NotifySceneEventSubscribers(const SceneNotifEvent& event)
{
    std::lock_guard<std::mutex> lk(eventSubscribersMutex);
    for (auto& [_, sub] : eventSubscribers)
    {
        sub(event);
    }

    if (navigationManager)
        navigationManager->Update(event);
}

void Scene::UnSubscribeForSceneEvent(IdType id)
{
    std::lock_guard<std::mutex> lk(eventSubscribersMutex);
    eventSubscribers.erase(id);
}

void Scene::AddGameObject(std::unique_ptr<GameObject> object, GameObject* parent)
{
    // LOG_DEBUG << "AddGameObject to queue: " << object->GetName();

    if (parent and GetGameObject(parent->GetId()) != nullptr)
    {
        // Parent already exist in scene
        LOG_DEBUG << "Parent already exist in scene add to queue: " << object->GetName() << " parent : " << *parent;
        AddGameObjectEvent event{.parentGameObject = parent->GetId(), .gameObject = std::move(object)};
        SendEvent(std::move(event));
    }
    else if (parent)
    {
        LOG_DEBUG << "Parent object is not added to scene. AddChild directly to: " << *parent;
        parent->AddChild(std::move(object));
    }
    else
    {
        if (not rootGameObject_)
        {
            LOG_WARN << "Root game object is not set!";
            return;
        }

        LOG_DEBUG << "AddGameObject to queue: " << object->GetName();
        AddGameObjectEvent event{.parentGameObject = rootGameObject_->GetId(), .gameObject = std::move(object)};
        SendEvent(std::move(event));
    }
}

void Scene::ChangeParent(IdType gameObject, IdType newParent)
{
    SendEvent(ChangeParentEvent{.newParentId = newParent, .gameObjectId = gameObject});
}

void Scene::ChangeParent(GameObject& gameObject, GameObject& newParent)
{
    SendEvent(ChangeParentEvent{.newParentId = newParent.GetId(), .gameObjectId = gameObject.GetId()});
}

void Scene::RemoveParent(GameObject& gameObject)
{
    SendEvent(ChangeParentEvent{.newParentId = rootGameObject_->GetId(), .gameObjectId = gameObject.GetId()});
}

void Scene::RemoveGameObject(IdType id)
{
    SendEvent(RemoveGameObjectEvent{.gameObjectId = id});
}

void Scene::RemoveGameObject(GameObject& object)
{
    SendEvent(RemoveGameObjectEvent{.gameObjectId = object.GetId()});
}

void Scene::ClearGameObjects()
{
    SendEvent(ClearGameObjectsEvent{});
}

GameObject* Scene::GetGameObject(uint32 id) const
{
    if (not rootGameObject_)
        return nullptr;

    if (id == 0)
        return rootGameObject_.get();

    if (gameObjectsIds_.count(id))
        return gameObjectsIds_.at(id);

    return rootGameObject_->GetChild(id);
}

GameObject* Scene::GetGameObject(const std::string& name) const
{
    if (rootGameObject_)
        return rootGameObject_->GetChild(name);

    return nullptr;
}

GameObject& Scene::GetRootGameObject()
{
    if (not rootGameObject_)
    {
        LOG_DEBUG << "Something went wrong. Not initilized scene?";
    }
    return *rootGameObject_;
}

CameraManager& Scene::GetCameraManager()
{
    return cameraManager;
}

const CameraManager& Scene::GetCameraManager() const
{
    return cameraManager;
}

int Scene::Initialize()
{
    LOG_DEBUG << "Initialize : " << name;
    if (guiElementFactory_ and guiManager_)
    {
        LOG_DEBUG << "Create hour text";

        std::stringstream hour;
        hour << Core::Time::hourminutes << dayNightCycle.GetHourMinuteSecond();
        auto text = guiElementFactory_->createText(hour.str());
        text->setScreenScale(vec2{0.1, 0.05});
        text->setScreenPostion(vec2{0.94, 0.97});
        // text->setTextureColor(Color{0.1f, 0.1f, 0.1f, 1.f});
        text->render.align = GUI::HorizontalAlign::RIGHT;

        hourGuiText_ = text.get();
        guiManager_->add(std::move(text));
    }
    return 0;
}
void Scene::PostInitialize()
{
}
int Scene::Update(Core::Time::Delta)
{
    if (hourGuiText_)
    {
        std::stringstream hour;
        hour << Core::Time::hourminutes << dayNightCycle.GetHourMinuteSecond();
        hourGuiText_->setText(hour.str());
        hourGuiText_->activate(true);
    }
    return 0;
}
std::optional<Physics::RayHit> Scene::getHeightPositionInWorld(float x, float z) const
{
    return physicsApi_->RayTest(vec3(x, 10000, z), vec3(x, -10000, z));
}
void Scene::SendEvent(SceneEvent&& event)
{
    std::lock_guard<std::mutex> lk(eventsMutex);
    events.push_back(std::move(event));
}

void Scene::SendEngineEvent(EngineEvent&& event)
{
    engineContext->AddEngineEvent(event);
}

EngineContext* Scene::getEngineContext()
{
    return engineContext;
}

DisplayManager* Scene::getDisplayManager()
{
    return displayManager_;
}

Input::InputManager* Scene::getInputManager()
{
    return inputManager_;
}

Components::ComponentController& Scene::getComponentController()
{
    return componentController_;
}
const Components::ComponentController& Scene::getComponentController() const
{
    return componentController_;
}
const WindParams& Scene::getWindParams() const
{
    return windParams;
}
void Scene::setWindParams(const WindParams& params)
{
    windParams = params;
}
void Scene::ChangeBackgroundColor(const Color& color)
{
    backgroundColor = color;
}
const Color& Scene::GetBackgroundColor() const
{
    return backgroundColor;
}
GUI::IElementFactory& Scene::GetGuiElementFactory()
{
    return *guiElementFactory_;
}
NavigationManager* Scene::GetNavigationManager() const
{
    return navigationManager.get();
}
DialogueManager* Scene::GetDialogueManager() const
{
    return dialogueManager_.get();
}
GUI::Manager& Scene::GetGuiManager()
{
    return *guiManager_;
}
}  // namespace GameEngine
