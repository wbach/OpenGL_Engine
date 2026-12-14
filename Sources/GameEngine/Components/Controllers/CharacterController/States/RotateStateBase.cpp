
#include "RotateStateBase.h"

#include <Logger/Log.h>

#include <cmath>

#include "../FsmContext.h"
#include "GameEngine/Components/Camera/ThridPersonCamera/ThridPersonCameraComponent.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterController.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Objects/GameObject.h"

namespace GameEngine
{
namespace Components
{
RotateStateBase::RotateStateBase(FsmContext& context, const std::optional<std::string>& jointGroupName, float rotateSpeed,
                                 const RotateAnimationClips& rotateAnimationClips, CameraRotationPolicy cameraRotationPolicy)
    : context_{context}
    , jointGroupName_{jointGroupName}
    , rotateAnimationClips_{rotateAnimationClips}
    , rotateSpeed_{rotateSpeed}
    , cameraComponent_{context.gameObject.GetComponent<ThridPersonCameraComponent>()}
    , cameraRotationPolicy_{cameraRotationPolicy}
{
}

void RotateStateBase::onEnter(const AnimationPlayEndEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const CrouchChangeStateEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const EndAttackEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const EquipEndStateEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const RotateLeftEvent& event)
{
    update(event);
    setRotateLeftAnim();
}

void RotateStateBase::onEnter(const RotateRightEvent& event)
{
    update(event);
    setRotateRightAnim();
}

void RotateStateBase::onEnter(const RotateTargetEvent& event)
{
    if (startRotationToTarget(event))
        setCurrentAnim();
}

void RotateStateBase::onEnter(const EndForwardMoveEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const EndBackwardMoveEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const EndMoveLeftEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const AimStopEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const DodgeEndEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const DisarmEndStateEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::onEnter(const EndMoveRightEvent&)
{
    setCurrentAnim();
}

void RotateStateBase::update(float deltaTime)
{
    if (cameraComponent_ and cameraComponent_->fsmContext)
    {
        cameraComponent_->fsmContext->yaw += context_.rotateStateData_.rotateSpeed_ * deltaTime;

        if (cameraRotationPolicy_ == CameraRotationPolicy::rotateOnlyCameraIfAvaiable)
            return;
    }

    if (context_.rotateToTarget)
        updateRotationToTarget(deltaTime);
    else
        updateFreeRotation(deltaTime);
}

void RotateStateBase::updateFreeRotation(float deltaTime)
{
    auto rotation = context_.rigidbody.GetRotation() *
                    glm::angleAxis(glm::radians(context_.rotateStateData_.rotateSpeed_ * deltaTime), glm::vec3(0.f, 1.f, 0.f));

    context_.rigidbody.SetRotation(rotation);
}

void RotateStateBase::updateRotationToTarget(float deltaTime)
{
    if (context_.rotateToTargetProgress >= 1.f)
        return;

    const vec3 worldUp{0.f, 1.f, 0.f};
    const vec3 localForward{0.f, 0.f, 1.f};

    auto from = context_.startRotation * localForward;
    auto to   = context_.targetRotation * localForward;

    // Pomijamy pitch i roll.
    from -= worldUp * glm::dot(from, worldUp);
    to -= worldUp * glm::dot(to, worldUp);

    const auto fromLength = glm::length(from);
    const auto toLength   = glm::length(to);

    if (fromLength < 0.0001f or toLength < 0.0001f)
    {
        finishRotation();
        return;
    }

    from /= fromLength;
    to /= toLength;

    // Kąt obrotu na płaszczyźnie XZ.
    const auto angle = std::acos(glm::clamp(glm::dot(from, to), -1.f, 1.f));

    if (angle < 0.0001f)
    {
        finishRotation();
        return;
    }

    // rotateSpeed_ oznacza stopnie na sekundę.
    const auto maxAngle = glm::radians(std::abs(rotateSpeed_)) * deltaTime;

    context_.rotateToTargetProgress += maxAngle / angle;
    context_.rotateToTargetProgress = glm::clamp(context_.rotateToTargetProgress, 0.f, 1.f);

    const auto newRotation = glm::slerp(context_.startRotation, context_.targetRotation, context_.rotateToTargetProgress);

    context_.rigidbody.SetRotation(newRotation);

    if (context_.rotateToTargetProgress >= 1.f)
        finishRotation();
}

void RotateStateBase::finishRotation()
{
    context_.rotateToTargetProgress = 1.f;
    context_.rigidbody.SetRotation(context_.targetRotation);

    context_.characterController.pushEventToQueue(EndRotationEvent{.transactionId = context_.rotationTransactionId});
    context_.rotationTransactionId = InvalidTransactionId;
    context_.rotateToTarget        = false;
}

bool RotateStateBase::startRotationToTarget(const RotateTargetEvent& event)
{
    context_.rotationTransactionId = event.transactionId;
    if (not context_.rotateToTarget or context_.targetRotation != event.target)
    {
        context_.startRotation          = context_.rigidbody.GetRotation();
        context_.targetRotation         = event.target;
        context_.rotateToTarget         = true;
        context_.rotateToTargetProgress = 0.f;
        return true;
    }

    return false;
}

void RotateStateBase::update(const RotateLeftEvent&)
{
    context_.rotateStateData_.rotateSpeed_ = std::abs(rotateSpeed_);
    context_.rotateToTarget                = false;
    context_.rotationTransactionId         = InvalidTransactionId;
}

void RotateStateBase::update(const RotateRightEvent&)
{
    context_.rotateStateData_.rotateSpeed_ = -std::abs(rotateSpeed_);
    context_.rotateToTarget                = false;
    context_.rotationTransactionId         = InvalidTransactionId;
}

void RotateStateBase::update(const RotateTargetEvent& event)
{
    startRotationToTarget(event);
}

void RotateStateBase::update(const AimStartEvent&)
{
    if (context_.rotateStateData_.rotateSpeed_ > 0.f)
        update(RotateLeftEvent{});
    else
        update(RotateRightEvent{});
}

void RotateStateBase::setRotateLeftAnim()
{
    if (not rotateAnimationClips_.left.empty() and not context_.animator.isAnimationPlaying(rotateAnimationClips_.left))
    {
        LOG_DEBUG << jointGroupName_;
        context_.animator.ChangeAnimation(rotateAnimationClips_.left, Animator::AnimationChangeType::smooth,
                                          PlayDirection::forward, jointGroupName_);
    }
}

void RotateStateBase::setRotateRightAnim()
{
    if (not rotateAnimationClips_.right.empty() and not context_.animator.isAnimationPlaying(rotateAnimationClips_.right))
    {
        LOG_DEBUG << jointGroupName_;
        context_.animator.ChangeAnimation(rotateAnimationClips_.right, Animator::AnimationChangeType::smooth,
                                          PlayDirection::forward, jointGroupName_);
    }
}

void RotateStateBase::setCurrentAnim()
{
    if (not context_.rotateToTarget)
    {
        if (context_.rotateStateData_.rotateSpeed_ > 0.01f)
            setRotateLeftAnim();
        else if (context_.rotateStateData_.rotateSpeed_ < -0.01f)
            setRotateRightAnim();

        return;
    }

    const vec3 worldUp{0.f, 1.f, 0.f};
    const vec3 localForward{0.f, 0.f, 1.f};

    auto from = context_.startRotation * localForward;
    auto to   = context_.targetRotation * localForward;

    // Pomijamy pitch i roll.
    from -= worldUp * glm::dot(from, worldUp);
    to -= worldUp * glm::dot(to, worldUp);

    const auto fromLength = glm::length(from);
    const auto toLength   = glm::length(to);

    if (fromLength < 0.0001f or toLength < 0.0001f)
        return;

    from /= fromLength;
    to /= toLength;

    const auto sinAngle = glm::dot(worldUp, glm::cross(from, to));
    const auto cosAngle = glm::clamp(glm::dot(from, to), -1.f, 1.f);

    const auto angle = std::atan2(sinAngle, cosAngle);

    if (angle > 0.f)
        setRotateRightAnim();
    else if (angle < 0.f)
        setRotateLeftAnim();
}

void RotateStateBase::setCurrentRotation()
{
    if (context_.rotateStateData_.rotateSpeed_ > 0.f)
        update(RotateLeftEvent{});
    else
        update(RotateRightEvent{});
}

void RotateStateBase::setCurrentAnimAndRotation()
{
    setCurrentAnim();
    setCurrentRotation();
}

void RotateStateBase::updateAnimationClipNames(const RotateAnimationClips& rotateAnimationClips)
{
    if (rotateAnimationClips_ != rotateAnimationClips)
    {
        rotateAnimationClips_ = rotateAnimationClips;
        setCurrentAnim();
    }
}

const RotateAnimationClips& RotateStateBase::getCurrentAnimationClips() const
{
    return rotateAnimationClips_;
}

}  // namespace Components
}  // namespace GameEngine
