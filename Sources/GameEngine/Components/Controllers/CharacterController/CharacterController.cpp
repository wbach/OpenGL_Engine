#include "CharacterController.h"

#include <Serialization/TreeNodeReadFunctions.h>
#include <Serialization/TreeNodeWriteFunctions.h>

#include <vector>

#include "AnimationClipNames.h"
#include "CharacterControllerFsm.h"
#include "FsmContext.h"
#include "GameEngine//Scene/Scene.hpp"
#include "GameEngine/Components/Animation/Animator.h"
#include "GameEngine/Components/CommonReadDef.h"
#include "GameEngine/Components/ComponentController.h"
#include "GameEngine/Components/ComponentsReadFunctions.h"
#include "GameEngine/Components/Controllers/CharacterController/AimController.h"
#include "GameEngine/Components/Controllers/CharacterController/States/CharacterControllerCommonDefs.h"
#include "GameEngine/Components/Controllers/CharacterController/States/DeathState.h"
#include "GameEngine/Components/Physics/CapsuleShape.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Components/Physics/SphereShape.h"
#include "GameEngine/Engine/Configuration.h"
#include "GameEngine/Objects/GameObject.h"
#include "GameEngine/Physics/CollisionContactInfo.h"
#include "Logger/Log.h"
#include "Logger/TypeName.h"
#include "Serializers/ReadFunctions.h"
#include "Serializers/Variables.h"
#include "Serializers/WriteFunctions.h"
#include "States/AimCrouchRotateState.h"
#include "Utils/Utils.h"

using namespace GameEngine::Components;
using namespace GameEngine::Components::Character;

namespace GameEngine
{
namespace Components
{
namespace
{
Animation::Joint dummyJoint;
bool isCollision(Physics::IPhysicsApi& physicsApi, const vec3& characterPosition, const vec3& offset)
{
    const auto raySource = characterPosition + offset;
    const auto rayTarget = characterPosition + (200.f * VECTOR_DOWN) + offset;

    if (auto maybeHit = physicsApi.RayTest(raySource, rayTarget))
    {
        auto distance = glm::length(maybeHit->pointWorld - raySource);
        return distance < 2.f;
    }
    else
    {
        return false;
    }
}
}  // namespace

struct CharacterController::Impl
{
    std::unique_ptr<FsmContext> fsmContext;
    std::unique_ptr<CharacterControllerFsm> stateMachine_;
    std::unique_ptr<AimController> aimController_;

    void CleanUp()
    {
        stateMachine_.reset();
        fsmContext.reset();
        aimController_->reset();
    }
};

REGISTER_COMPONENT(CharacterController)

CharacterController::CharacterController(ComponentContext& componentContext, GameObject& gameObject)
    : Component(componentContext, gameObject)
    , upperBodyGroupName{""}
    , lowerBodyGroupName{""}
    , equipTimeStamp{-1.0}
    , disarmTimeStamp{-1.0}
    , rigidbody_{nullptr}
    , shapeSize_(1.f)
    , aimJointName_{"mixamorig:Spine2"}
{
    impl = std::make_unique<CharacterController::Impl>();

    auto createAttackAnimatioElement = [](std::vector<AttackAnimation>& clips)
    {
        clips.emplace_back();
        auto& newClip = clips.back();

        return CustomStructure{.name   = Utils::GetTypeName<AttackAnimation>(),
                               .fields = {MakeEnumField("State type", &newClip.stateType),
                                          {"ClipSequnce", FieldType::VectorOfStrings, &newClip.clipsSequence}}};
    };
    disarmedAttackClips.createElement = [this, createAttackAnimatioElement]()
    { return createAttackAnimatioElement(animationClipsNames_.disarmed.attack); };

    armedAttackClips.createElement = [this, createAttackAnimatioElement]()
    { return createAttackAnimatioElement(animationClipsNames_.armed.attack); };

    auto initElements = [](std::vector<CustomStructure>& out, std::vector<AttackAnimation>& clips)
    {
        for (auto& attackAnimation : clips)
        {
            out.push_back(
                CustomStructure{.name   = Utils::GetTypeName<AttackAnimation>(),
                                .fields = {MakeEnumField("State type", &attackAnimation.stateType),
                                           {"ClipSequnce", FieldType::VectorOfStrings, &attackAnimation.clipsSequence}}});
        }
    };

    disarmedAttackClips.initElements = [this, initElements](std::vector<CustomStructure>& out)
    { initElements(out, animationClipsNames_.disarmed.attack); };

    armedAttackClips.initElements = [this, initElements](std::vector<CustomStructure>& out)
    { initElements(out, animationClipsNames_.armed.attack); };
}

CharacterController::~CharacterController()
{
}
void CharacterController::CleanUp()
{
    LOG_DEBUG << "[" << thisObject_.GetName() << "] "
              << "Cleanup";

    onPostStartCleanup();
    onStartCleanup();

    LOG_DEBUG << "[" << thisObject_.GetName() << "] "
              << "Cleanup done";
}
void CharacterController::ReqisterFunctions()
{
    RegisterFunction(FunctionType::Awake, std::bind(&CharacterController::Awake, this), MakeDependencies<CapsuleShape>());
    RegisterFunction(FunctionType::OnStart, std::bind(&CharacterController::OnStart, this));
    RegisterFunction(FunctionType::PostStart, std::bind(&CharacterController::PostStart, this));
    RegisterFunction(FunctionType::Update, std::bind(&CharacterController::Update, this));
}

void CharacterController::Reload()
{
    CleanUp();
    Awake();
    OnStart();
    PostStart();
}

void CharacterController::Awake()
{
    if (auto capsuleShape = thisObject_.GetComponent<CapsuleShape>())
    {
        const auto& scale = thisObject_.GetWorldTransform().GetScale();
        shapeSize_        = capsuleShape->GetRadius() * glm::compMax(vec2(scale.x, scale.z));
    }
}
void CharacterController::OnStart()
{
    if (onStartCalled)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] "
                  << "Already called!";
        return;
    }

    rigidbody_ = thisObject_.GetComponent<Rigidbody>();
    animator_  = thisObject_.GetComponent<Animator>();

    if (animator_ and rigidbody_)
    {
        auto aimJoint = animator_->GetJoint(aimJointName_);
        if (not aimJoint)
            LOG_ERROR << "[" << thisObject_.GetName() << "] Aim joint not found : " << aimJointName_;

        impl->aimController_ =
            std::make_unique<AimController>(componentContext_.scene_, thisObject_, componentContext_.inputManager_,
                                            aimJoint ? *aimJoint : dummyJoint, animationClipsNames_.aim.draw);

        impl->fsmContext.reset(new FsmContext{thisObject_,
                                              componentContext_.physicsApi_,
                                              *rigidbody_,
                                              *animator_,
                                              *this,
                                              componentContext_.inputManager_,
                                              *impl->aimController_,
                                              impl->stateMachine_,
                                              {},
                                              {},
                                              animationClipsNames_,
                                              upperBodyGroupName,
                                              lowerBodyGroupName,
                                              {equipTimeStamp, disarmTimeStamp},
                                              moveSpeeds_.walkSpeed,
                                              moveSpeeds_.runSpeed,
                                              moveSpeeds_.crouchSpeed,
                                              moveSpeeds_.sprintSpeed,
                                              dodgeSpeed});
        auto& context = *impl->fsmContext;

        // clang-format off
        impl->stateMachine_ = std::make_unique<CharacterControllerFsm>(
            "[" + thisObject_.GetName() + "][CharacterControllerFsm]",
            DisarmedIdleState(context),
            DisarmedIdleCrouchState(context),
            DisarmedAttackState(context),
            DisarmedAttackAndRunState(context),
            DisarmedAttackAndWalkState(context),
            DisarmedAttackAndRotateState(context),
            DisarmedAttackAndRunAndRotateState(context),
            DisarmedAttackAndWalkAndRotateState(context),
            DisarmedRunState(context),
            DisarmedRotateState(context),
            DisarmedCrouchRotateState(context),
            DisarmedRunAndRotateState(context),
            DisarmedWalkState(context),
            DisarmedWalkAndRotateState(context),
            DisarmedCrouchWalkAndRotateState(context),
            DisarmedCrouchWalkState(context),
            DisarmedSprintState(context),
            DisarmedSprintAndRotateState(context),
            IdleArmedChangeState(context),
            IdleCrouchArmedChangeState(context),
            RotateArmedChangeState(context),
            CrouchRotateArmedChangeState(context),
            RunArmedChangeState(context),
            RunAndRotateArmedChangeState(context),
            WalkArmedChangeState(context),
            WalkAndRotateArmedChangeState(context),
            CrouchWalkAndRotateArmedChangeState(context),
            CrouchWalkArmedChangeState(context),
            ArmedIdleState(context),
            ArmedIdleCrouchState(context),
            ArmedAttackState(context),
            ArmedAttackAndRotateState(context),
            ArmedAttackAndRunAndRotateState(context),
            ArmedAttackAndWalkAndRotateState(context),
            ArmedRunState(context),
            ArmedRotateState(context),
            ArmedCrouchRotateState(context),
            ArmedRunAndRotateState(context),
            ArmedWalkState(context),
            ArmedWalkAndRotateState(context),
            ArmedCrouchWalkAndRotateState(context),
            ArmedCrouchWalkState(context),
            ArmedSprintState(context),
            ArmedSprintAndRotateState(context),
            ArmedAttackAndRunState(context),
            ArmedAttackAndWalkState(context),
            JumpState(context),
            DodgeState(context),
            AimState(context),
            AimCrouchState(context),
            AimCrouchWalkState(context),
            AimCrouchRotateState(context),
            AimCrouchWalkAndRotateState(context),
            AimRotateState(context),
            AimWalkState(context),
            AimWalkAndRotateState(context),
            RecoilState(context),
            RecoilCrouchState(context),
            RecoilCrouchWalkState(context),
            RecoilRotateState(context),
            RecoilWalkState(context),
            RecoilWalkAndRotateState(context),
            RecoilCrouchRotateState(context),
            RecoilCrouchWalkAndRotateState(context),
            DrawArrowState(context),
            DrawArrowCrouchState(context),
            DrawArrowRotateState(context),
            DrawArrowWalkState(context),
            DrawArrowWalkAndRotateState(context),
            DrawArrowCrouchWalkState(context),
            DrawArrowCrouchRotateState(context),
            DrawArrowCrouchWalkAndRotateState(context),
            FallingState(context),
            DialogState(context, *componentContext_.scene_.GetDialogueManager()),
            HurtState(context),
            DeathState(context));
        // clang-format on

        rigidbody_->SetAngularFactor(0.f);

        for (auto& clip : animationClipsNames_.equip)
        {
            animator_->setPlayOnceForAnimationClip(clip);
        }

        for (auto& clip : animationClipsNames_.disarm)
        {
            animator_->setPlayOnceForAnimationClip(clip);
        }

        animator_->setPlayOnceForAnimationClip(animationClipsNames_.disarmed.jump);
        animator_->setPlayOnceForAnimationClip(animationClipsNames_.disarmed.posture.stand.hurt);
        animator_->setPlayOnceForAnimationClip(animationClipsNames_.disarmed.posture.stand.death);

        // animator_->alignAnimations(animationClipsNames_.disarm, animationClipsNames_.disarmed.idle);

        for (const auto& attack : animationClipsNames_.armed.attack)
        {
            for (auto& clip : attack.clipsSequence)
            {
                animator_->setPlayOnceForAnimationClip(clip);
            }
        }
        for (const auto& attack : animationClipsNames_.disarmed.attack)
        {
            for (auto& clip : attack.clipsSequence)
            {
                animator_->setPlayOnceForAnimationClip(clip);
            }
        }

        animator_->SetAnimation(animationClipsNames_.disarmed.posture.stand.idle);

        auto lowerBodyGroupIter = animator_->jointGroups_.find(lowerBodyGroupName);
        if (lowerBodyGroupIter == animator_->jointGroups_.end())
        {
            LOG_DEBUG << "[" << thisObject_.GetName() << "] Animator Insert jointGroup : " << lowerBodyGroupName;
            animator_->jointGroups_.insert({lowerBodyGroupName, {}});
            lowerBodyGroupNameInAnimator = lowerBodyGroupName;
        }

        auto upperBodyGroupIter = animator_->jointGroups_.find(upperBodyGroupName);
        if (upperBodyGroupIter == animator_->jointGroups_.end())
        {
            LOG_DEBUG << "[" << thisObject_.GetName() << "] Animator Insert jointGroup : " << upperBodyGroupName;
            animator_->jointGroups_.insert({upperBodyGroupName, {}});
            upperBodyGroupNameInAnimator = upperBodyGroupName;
        }
    }
    else
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] Animator or rigidbody_ not exist in object";
    }

    onStartCalled = true;
}

void CharacterController::PostStart()
{
    if (not rigidbody_)
    {
        return;
    }

    if (not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] State machine is not ready!";
        return;
    }

    LOG_DEBUG << "[" << thisObject_.GetName() << "] PostStart";
    const auto& scale = thisObject_.GetWorldTransform().GetScale();

    auto capsuleRadius = shapeSize_ / glm::compMax(vec2(scale.x, scale.z));
    LOG_DEBUG << "[" << thisObject_.GetName() << "] PostStart2 " << scale;

    // Shared ground filter for enter/exit so wall contacts do not count as landing/leaving ground.
    // Bullet's m_normalWorldOnB points from body B toward A; flip when the character is body B
    // so the normal consistently points from the other object toward the character (up for floors).
    auto isGroundContact = [&, capsuleRadius](const Physics::CollisionContactInfo& collisionInfo)
    {
        const auto& characterPosition     = thisObject_.GetWorldTransform().GetPosition();
        const auto characterPosWithOffset = characterPosition + vec3(0, capsuleRadius, 0);
        const bool characterIsBody1       = rigidbody_->GetId() == collisionInfo.rigidbodyId1;

        const float contactY = characterIsBody1 ? collisionInfo.pos2.y : collisionInfo.pos1.y;
        if (contactY > characterPosWithOffset.y)
        {
            return false;
        }

        vec3 collisionNormal = collisionInfo.normal;
        if (not characterIsBody1)
        {
            collisionNormal = -collisionNormal;
        }

        constexpr float groundThreshold = 0.7f;
        return collisionNormal.y > groundThreshold;
    };

    // TO DO : this subcribtion will be invalide when rigibody is removed or deactivated. Use common system in controller for
    // handle state of dependencies
    groundExitSubId = componentContext_.physicsApi_.setCollisionCallback(
        rigidbody_->GetId(),
        Physics::CollisionDetection{
            .action = Physics::CollisionDetection::Action::onExit,
            .type   = Physics::CollisionDetection::Type::repeat,
            .callback =
                [&, capsuleRadius](const auto&)
            {
                impl->fsmContext->isOnAir = true;

                if (impl->stateMachine_->isCurrentStateOfType<JumpState>())
                {
                    LOG_DEBUG << "[" << thisObject_.GetName() << "] push JumpConfirmEvent";
                    pushEventToQueue(JumpConfirmEvent{});
                    return;
                }

                const auto& characterPosition = thisObject_.GetWorldTransform().GetPosition();

                bool isAwayFromGround{true};

                auto& papi = componentContext_.physicsApi_;

                // Check for ground more reliably by testing multiple positions
                // and ensuring we check the normal direction
                std::vector<vec3> testPositions;
                // Test center position first, then spread around to make sure we don't miss ground
                testPositions.emplace_back(0.f, capsuleRadius, 0.f);
                testPositions.emplace_back(capsuleRadius, capsuleRadius, 0.f);
                testPositions.emplace_back(-capsuleRadius, capsuleRadius, 0.f);
                testPositions.emplace_back(0.f, capsuleRadius, capsuleRadius);
                testPositions.emplace_back(0.f, capsuleRadius, -capsuleRadius);

                for (const auto& offset : testPositions)
                {
                    if (isCollision(papi, characterPosition, offset))
                    {
                        isAwayFromGround = false;
                        break;
                    }
                }

                if (isAwayFromGround)
                {
                    pushEventToQueue(StartFallingEvent{});
                }
            },
            .ignoredList = {},
            .predicate   = isGroundContact,
        });
    LOG_DEBUG << "[" << thisObject_.GetName() << "] PostStart2 " << scale;
    groundEnterSubId = componentContext_.physicsApi_.setCollisionCallback(
        rigidbody_->GetId(), Physics::CollisionDetection{.action = Physics::CollisionDetection::Action::onEnter,
                                                         .type   = Physics::CollisionDetection::Type::repeat,
                                                         .callback =
                                                             [&](const auto& collisionInfos)
                                                         {
                                                             if (not collisionInfos.empty())
                                                             {
                                                                 pushEventToFrontQueue(GroundDetectionEvent{});
                                                                 impl->fsmContext->isOnAir = false;
                                                             }
                                                         },
                                                         .ignoredList = {},
                                                         .predicate   = isGroundContact});
    LOG_DEBUG << "[" << thisObject_.GetName() << "] PostStart end";
    onPostStartCalled = true;
}
void CharacterController::processEvent()
{
    EventQueue tmpEventsQueue;

    int safetyCounter    = 0;
    const int maxBatches = 10;

    while (safetyCounter < maxBatches)
    {
        {
            std::lock_guard<std::mutex> lk(eventQueueMutex);
            if (eventQueue.empty())
            {
                return;
            }
            tmpEventsQueue = std::move(eventQueue);
        }

        for (auto& event : tmpEventsQueue)
        {
            handleEvent(event);
        }

        ++safetyCounter;
    }
}
void CharacterController::Update()
{
    if (not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] State machine is not ready!";
        return;
    }

    processEvent();

    if (rigidbody_ and rigidbody_->IsReady())
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] CharacterController::Update: Updating state machine";
        impl->stateMachine_->visitCurrentState([&](auto statePtr)
                                               { statePtr->update(Core::Time::Sec(componentContext_.time_.deltaTime)); });
    }
    else
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] Rigidbody is not ready! "
                 << " rigidbody_ : " << (rigidbody_ ? "ready" : "not ready")
                 << " rigidbody_->IsReady() : " << (rigidbody_ and rigidbody_->IsReady() ? "ready" : "not ready");
    }
}
void CharacterController::handleEvent(const CharacterControllerEvent& event)
{
    if (not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] State machine is not ready!";
        return;
    }
    auto passEventToMachine = [&](const auto& e)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] Handling event: " << Utils::GetTypeName(e)
                  << " in state: " << impl->stateMachine_->getCurrentStateName();
        impl->stateMachine_->handle(e);
    };
    std::visit(passEventToMachine, event);
    notifyEvent(event);
}
float CharacterController::getShapeSize() const
{
    return shapeSize_;
}
void CharacterController::read(const TreeNode& node)
{
    Character::Read(node.getChild(CSTR_ANIMATION_CLIPS), animationClipsNames_);
    ::Read(node.getChild(CSTR_EQUIP_TIMESTAMP), equipTimeStamp);
    ::Read(node.getChild(CSTR_DISARM_TIMESTAMP), disarmTimeStamp);
    ::Read(node.getChild(CSTR_AIM_JOINT_NAME), aimJointName_);
    ::Read(node.getChild(CSTR_DODGE_SPEED), dodgeSpeed);

    disarmedAttackClips.init();
    armedAttackClips.init();
}
void CharacterController::write(TreeNode& node) const
{
    Character::write(node.addChild(CSTR_ANIMATION_CLIPS), animationClipsNames_);
    ::write(node.addChild(CSTR_EQUIP_TIMESTAMP), equipTimeStamp);
    ::write(node.addChild(CSTR_DISARM_TIMESTAMP), disarmTimeStamp);
    ::write(node.addChild(CSTR_AIM_JOINT_NAME), aimJointName_);
    ::write(node.addChild(CSTR_DODGE_SPEED), dodgeSpeed);
}
void CharacterController::pushEventToQueue(const CharacterControllerEvent& event)
{
    std::lock_guard<std::mutex> lk(eventQueueMutex);
    eventQueue.push_back(event);
}
std::string CharacterController::getCurrentStateName() const
{
    if (not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] State machine is not ready!";
        return {};
    }
    return impl->stateMachine_->getCurrentStateName();
}
bool CharacterController::isAlive() const
{
    if (not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] State machine is not ready!";
        return {};
    }
    return not impl->stateMachine_->isCurrentStateOfType<DeathState>();
}
IdType CharacterController::subscribeForEvent(EventSubCallback callback)
{
    auto id = eventSubscribersIdPool.getId();
    eventSubscribers.emplace(id, std::move(callback));
    return id;
}
void CharacterController::unsubscribeForEvent(IdType id)
{
    eventSubscribersIdPool.releaseId(id);
    eventSubscribers.erase(id);
}
void CharacterController::notifyEvent(const CharacterControllerEvent& event)
{
    auto subscribersCopy = eventSubscribers;

    for (const auto& [id, callback] : subscribersCopy)
    {
        if (eventSubscribers.contains(id))
        {
            callback(event);
        }
    }
}
void CharacterController::onPostStartCleanup()
{
    if (not onPostStartCalled)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] Nothing to do.";
        return;
    }

    if (groundEnterSubId)
    {
        componentContext_.physicsApi_.celarCollisionCallback(groundEnterSubId);
        groundEnterSubId.reset();
    }
    if (groundExitSubId)
    {
        componentContext_.physicsApi_.celarCollisionCallback(groundExitSubId);
        groundExitSubId.reset();
    }
    onPostStartCalled = false;
}
void CharacterController::onStartCleanup()
{
    if (not onStartCalled)
    {
        LOG_DEBUG << "[" << thisObject_.GetName() << "] Nothing to do.";
        return;
    }

    impl->CleanUp();

    if (not lowerBodyGroupNameInAnimator.empty())
    {
        if (animator_)
            animator_->jointGroups_.erase(lowerBodyGroupName);
        lowerBodyGroupNameInAnimator.clear();
    }
    if (not upperBodyGroupNameInAnimator.empty())
    {
        if (animator_)
            animator_->jointGroups_.erase(lowerBodyGroupName);
        upperBodyGroupNameInAnimator.clear();
    }

    animator_  = nullptr;
    rigidbody_ = nullptr;

    onStartCalled = false;
}

template <typename StateT, typename... Tags>
bool matchesAnyTag(const std::type_info& targetTag)
{
    return ((std::derived_from<StateT, Tags> && typeid(Tags) == targetTag) || ...);
}

bool CharacterController::isCurrentStateTaggedImpl(const std::type_info& tagType) const
{
    if (not impl or not impl->stateMachine_)
    {
        LOG_WARN << "[" << thisObject_.GetName() << "] not ready!";
        return false;
    }

    return std::visit(
        [&](auto* statePtr) -> bool
        {
            if (not statePtr)
                return false;

            using ConcreteState = std::remove_pointer_t<decltype(statePtr)>;
            return typeid(ConcreteState) == tagType ||
                   matchesAnyTag<ConcreteState, Run, Walk, Sprint, Disarmed, Armed, Stand, Crouch, MoveStateBase, RotateStateBase,
                                 ArmedChangeStateBase>(tagType);
        },
        impl->stateMachine_->currentState);
}
}  // namespace Components
}  // namespace GameEngine
