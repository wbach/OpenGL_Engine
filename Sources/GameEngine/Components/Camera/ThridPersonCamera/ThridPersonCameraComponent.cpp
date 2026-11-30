#include "ThridPersonCameraComponent.h"

#include <Input/InputManager.h>
#include <Core/Fsm/Fsm.h>
#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>
#include <Containers/Variant.h>

#include "GameEngine/Camera/CustomCamera.h"
#include "GameEngine/Components/Camera/CameraComponent.h"
#include "GameEngine/Components/Camera/ThridPersonCamera/Fsm/States/ScriptedState.h"
#include "GameEngine/Components/Camera/ThridPersonCamera/Fsm/ThridPersonCameraEvents.h"
#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Components/ComponentType.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Scene/Scene.hpp"
#include "Logger/Log.h"
#include "glm/glm.hpp"

namespace GameEngine
{
namespace Components
{
using namespace Camera;
namespace
{
constexpr char CSTR_RUN_CAMERA_LOCAL_POS[] = "runLocalCameraPos";
constexpr char CSTR_OVERRIDE_CAMERA_POS[]  = "overrideCameraPos";
constexpr char CSTR_AIM_CAMERA_LOCAL_POS[] = "aimLocalCameraPos";
}  // namespace

REGISTER_COMPONENT(ThridPersonCameraComponent)

ThridPersonCameraComponent::ThridPersonCameraComponent(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
{
}

void ThridPersonCameraComponent::CleanUp()
{
    fsm.reset();
    fsmContext.reset();

    if (subscribtionOnTransformSnapshot)
    {
        thisObject_.UnsubscribeOnWorldTransfromSnapsot(*subscribtionOnTransformSnapshot);
        subscribtionOnTransformSnapshot.reset();
    }

    if (mouseMovementSubId)
    {
        componentContext_.inputManager_.UnsubscribeSubscribeOnMouseMove(*mouseMovementSubId);
        mouseMovementSubId.reset();
    }
}

void ThridPersonCameraComponent::ReqisterFunctions()
{
    RegisterFunction(FunctionType::Awake, [this]() { awake(); });
    RegisterFunction(FunctionType::OnStart, [this]() { init(); });
    RegisterFunction(FunctionType::Update,
                     [this]()
                     {
                         if (not fsmContext)
                         {
                             return;
                         }

                         if (fsmContext->camera.IsLocked())
                         {
                             return;
                         }

                         processEvent();
                     });
}

void ThridPersonCameraComponent::Reload()
{
}

std::tuple<float, float> ThridPersonCameraComponent::getRotation() const
{
    if (fsmContext)
    {
        return std::make_tuple(fsmContext->pitch, fsmContext->yaw);
    }
    return {};
}

vec3 ThridPersonCameraComponent::getDirection() const
{
    vec3 dir(1.f);
    auto yaw   = ToRadians(fsmContext->yaw - 90);
    auto pitch = -ToRadians(fsmContext->pitch);

    auto xzLen = cosf(pitch);
    dir.x      = xzLen * cos(yaw);
    dir.y      = sinf(pitch);
    dir.z      = xzLen * sinf(-yaw);
    return glm::normalize(dir);
}

void ThridPersonCameraComponent::awake()
{
    if (not componentContext_.scene_.getDisplayManager())
    {
        LOG_ERROR << "Display manager not set!";
        return;
    }

    maybeCameraComponent = thisObject_.GetComponentInChild<CameraComponent>();
    if (not maybeCameraComponent)
    {
        LOG_DEBUG << "No camera component in game object, adding new object with camera component";
        auto cameraGo                    = componentContext_.scene_.CreateGameObject("Camera");
        maybeCameraComponent             = &cameraGo->AddComponent<CameraComponent>();
        maybeCameraComponent->settings   = CameraComponent::Settings::GlobalConfig;
        maybeCameraComponent->mainCamera = true;
        maybeCameraComponent->SetPosition(runLocalCameraPos);
        maybeCameraComponent->LookAt(vec3(0, thisObject_.GetLocalTransform().GetScale().y, 0));
        componentContext_.scene_.AddGameObject(std::move(cameraGo), &thisObject_);
    }
}

void ThridPersonCameraComponent::init()
{
    if (not maybeCameraComponent)
        return;

    fsmContext.reset(new Context{
        .inputManager    = componentContext_.inputManager_,
        .displayManager  = *componentContext_.scene_.getDisplayManager(),
        .gameObject      = thisObject_,
        .camera          = *maybeCameraComponent,
        .cameraPositions = {.run = overrideCameraPos
                                       ? runLocalCameraPos
                                       : maybeCameraComponent->GetParentGameObject().GetLocalTransform().GetPosition(),
                            .aim = aimLocalCameraPos}});

    auto& cameraManager = componentContext_.scene_.GetCameraManager();
    cameraManager.ActivateCamera(&fsmContext->camera);
    cameraManager.SetCameraAsMain(&fsmContext->camera);

    fsm = std::make_unique<ThridPersonCameraFsm>(FollowingState(*fsmContext), RotateableRunState(*fsmContext),
                                                 AimState(*fsmContext), TransitionState(*fsmContext), ScriptedState{*fsmContext});

    fsm->handle(InitEvent{});
    componentContext_.inputManager_.SetReleativeMouseMode(true);

    subscribtionOnTransformSnapshot = thisObject_.SubscribeOnWorldTransfomSnapshot(
        [&](const auto& transformContext)
        {
            if (fsmContext)
            {
                fsmContext->lookAtTransformContext = transformContext;
                fsmContext->camera.Update();
                // std::apply([](auto&&... state) { ((state.update()), ...); }, fsm->states);
            }
        });

    mouseMovementSubId = componentContext_.inputManager_.SubscribeOnMouseMove(
        [this](const auto& delta)
        {
            if (fsm and not fsmContext->camera.IsLocked())
                fsm->handle(MouseMoveEvent{.move = delta});
        });
}

void ThridPersonCameraComponent::processEvent()
{
    if (fsm and not eventQueue.empty())
    {
        auto tmpEvents = std::move(eventQueue);
        for (auto& event : tmpEvents)
        {
            std::visit([&](const auto& e) { fsm->handle(e); }, event);
        }
    }
}
void ThridPersonCameraComponent::read(const TreeNode& node)
{
    ::Read(node.getChild(CSTR_RUN_CAMERA_LOCAL_POS), runLocalCameraPos);
    ::Read(node.getChild(CSTR_AIM_CAMERA_LOCAL_POS), aimLocalCameraPos);
    ::Read(node.getChild(CSTR_OVERRIDE_CAMERA_POS), overrideCameraPos);
}
void ThridPersonCameraComponent::write(TreeNode& node) const
{
    ::write(node.addChild(CSTR_RUN_CAMERA_LOCAL_POS), runLocalCameraPos);
    ::write(node.addChild(CSTR_AIM_CAMERA_LOCAL_POS), aimLocalCameraPos);
    ::write(node.addChild(CSTR_OVERRIDE_CAMERA_POS), overrideCameraPos);
}
}  // namespace Components
}  // namespace GameEngine
