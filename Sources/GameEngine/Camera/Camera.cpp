#include "Camera.h"

#include <Logger/Log.h>
#include <Math/GLM/GLMUtils.h>
#include <Utils/Utils.h>

#include <algorithm>
#include <memory>

#include "GameEngine/Renderers/Projection/PerspectiveProjection.h"

namespace GameEngine
{
namespace
{
const float NOTIF_EPSILON{std::numeric_limits<float>::epsilon()};
}  // namespace

Camera::Camera()
    : Camera(0, 0)
{
}
Camera::Camera(float pitch, float yaw)
    : Camera(std::make_unique<PerspectiveProjection>(), pitch, yaw)
{
}
Camera::Camera(const vec3& position, const vec3& lookAt)
    : Camera(std::make_unique<PerspectiveProjection>(), position, lookAt)
{
}
Camera::Camera(std::unique_ptr<IProjection> projection, float pitch, float yaw)
    : lock_(false)
    , idPool_(0)
    , position_(0.f)
    , rotation_(DegreesVec3(pitch, yaw, 0.f))
    , projection_(std::move(projection))
    , viewMatrix_(1.f)
    , lastNotifiedPosition_(0.f)
    , lastNotifRotation_(DegreesVec3(0.f))
{
    projection_->SubscribeForGlobalConfigChange();
    UpdateMatrix();
}
Camera::Camera(std::unique_ptr<IProjection> projection, const vec3& position, const vec3& lookAt)
    : lock_(false)
    , position_(position)
    , rotation_(DegreesVec3(0.f, 0.f, 0.f))
    , projection_(std::move(projection))
    , viewMatrix_(1.f)
    , lastNotifiedPosition_(0.f)
    , lastNotifRotation_(DegreesVec3(0.f))
{
    projection_->SubscribeForGlobalConfigChange();
    LookAt(lookAt);
}
void Camera::UpdateImpl()
{
}
void Camera::Update()
{
    if (not lock_)
        UpdateImpl();
}
void Camera::Lock()
{
    lock_ = true;
}
void Camera::Unlock()
{
    lock_ = false;
}
bool Camera::IsLocked() const
{
    return lock_;
}
void Camera::UpdateMatrix()
{
    UpdateViewMatrix();
    projectionViewMatrix_ = projection_->GetMatrix() * viewMatrix_;
}
void Camera::SetPosition(const vec3& position)
{
    position_ = position;
    NotifySubscribers();
}
void Camera::NotifySubscribers()
{
    auto l1 = glm::length(position_ - lastNotifiedPosition_);
    auto l2 = glm::length(rotation_.value_ - lastNotifRotation_.value_);

    if (l1 > NOTIF_EPSILON or l2 > NOTIF_EPSILON)
    {
        for (auto& sub : subscribers_)
        {
            sub.second(*this);
        }
        lastNotifRotation_    = rotation_;
        lastNotifiedPosition_ = position_;
    }
}
IdType Camera::SubscribeOnChange(std::function<void(const ICamera&)> callback)
{
    auto id = idPool_.getId();
    subscribers_.push_back({id, callback});
    return id;
}
void Camera::UnsubscribeOnChange(IdType id)
{
    if (not subscribers_.empty())
    {
        auto iter = std::find_if(subscribers_.begin(), subscribers_.end(), [id](const auto& p) { return p.first == id; });

        if (iter != subscribers_.end())
        {
            subscribers_.erase(iter);
            idPool_.releaseId(id);
        }
    }
}
void Camera::LookAt(const vec3& lookAtPosition)
{
    rotation_.value_ = Utils::lookAt(lookAtPosition, position_);
    CalculateDirection();
    UpdateMatrix();
    NotifySubscribers();
}
const vec3& Camera::GetDirection() const
{
    return direction_;
}
const vec3& Camera::GetPosition() const
{
    return position_;
}
const Rotation& Camera::GetRotation() const
{
    return rotation_;
}
float Camera::GetPitch() const
{
    return rotation_.GetEulerDegrees()->x;
}
void Camera::SetPitch(float angle)
{
    glm::quat pitch  = glm::angleAxis(glm::radians(angle), vec3(1.f, 0.f, 0.f));
    glm::quat yaw    = glm::angleAxis(glm::yaw(rotation_.value_), vec3(0.f, 1.f, 0.f));
    rotation_.value_ = glm::normalize(pitch * yaw);
    CalculateDirection();
    NotifySubscribers();
}
void Camera::SetRotation(const Rotation& rotation)
{
    rotation_ = rotation;
    NotifySubscribers();
}
float Camera::GetYaw() const
{
    return rotation_.GetEulerDegrees()->y;
}
void Camera::SetYaw(float angle)
{
    glm::quat pitch  = glm::angleAxis(glm::pitch(rotation_.value_), vec3(1.f, 0.f, 0.f));
    glm::quat yaw    = glm::angleAxis(glm::radians(angle), vec3(0.f, 1.f, 0.f));
    rotation_.value_ = glm::normalize(pitch * yaw);
    CalculateDirection();
    NotifySubscribers();
}
void Camera::CalculateDirection()
{
    direction_ = glm::normalize(VECTOR_BACKWARD * rotation_.value_);
}
void Camera::UpdateViewMatrix()
{
    rotationMatrix_    = glm::mat4_cast(rotation_.value_);
    translationMatrix_ = glm::translate(-position_);

    viewMatrix_ = rotationMatrix_ * translationMatrix_;
    CalculateDirection();
}
const mat4& Camera::GetViewMatrix() const
{
    return viewMatrix_;
}
void Camera::IncreaseYaw(float yaw)
{
    rotation_.value_ *= glm::normalize(glm::angleAxis(glm::radians(yaw), glm::vec3(0.f, 1.f, 0.f)));
    CalculateDirection();
    NotifySubscribers();
}
void Camera::IncreasePitch(float pitch)
{
    glm::quat qPitch = glm::angleAxis(glm::radians(pitch), glm::vec3(1, 0, 0));
    rotation_.value_ = glm::normalize(qPitch * rotation_.value_);
    CalculateDirection();
    NotifySubscribers();
}
void Camera::IncreasePosition(const vec3& v)
{
    position_.x += v.x;
    position_.y += v.y;
    position_.z += v.z;
    NotifySubscribers();
}
void Camera::IncreasePositionX(float x)
{
    position_.x += x;
    NotifySubscribers();
}
void Camera::IncreasePositionY(float y)
{
    position_.y += y;
    NotifySubscribers();
}
void Camera::IncreasePositionZ(float z)
{
    position_.z += z;
    NotifySubscribers();
}
void Camera::IncreasePositionXZ(const vec2& v)
{
    position_.x += v.x;
    position_.z += v.y;
    NotifySubscribers();
}
const mat4& Camera::GetProjectionMatrix() const
{
    return projection_->GetMatrix();
}
const mat4& Camera::GetProjectionViewMatrix() const
{
    return projectionViewMatrix_;
}
const IProjection& Camera::GetProjection() const
{
    return *projection_;
}
void Camera::SetDirectionAndUp(const vec3& dir, const vec3& up)
{
    rotation_.value_ = Utils::createQuaternionFromDirectionUp(dir, up);
    CalculateDirection();
    UpdateMatrix();
    NotifySubscribers();
}
glm::vec3 Camera::GetForward() const
{
    return rotation_.value_ * glm::vec3(0, 0, -1);
}
void Camera::SetDirection(const vec3& inputDir)
{
    rotation_ = Utils::lookAtDirection(-inputDir);
}
void Camera::UpdatePerFrameBuffer()
{
    UpdateMatrix();
    perFrameBuffer.ProjectionViewMatrix = projectionViewMatrix_;
    perFrameBuffer.cameraPosition       = position_;
    perFrameBuffer.projection           = projection_ ? projection_->GetBufferParams() : vec4(0);
}
const PerFrameBuffer& Camera::GetPerFrameBuffer() const
{
    return perFrameBuffer;
}
}  // namespace GameEngine
