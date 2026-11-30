#pragma once
#include <GameEngine/Components/Animation/AnimationClipInfo.h>
#include <Types.h>

#include <atomic>
#include <cstddef>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Common.h"
#include "GameEngine/Animations/AnimationClip.h"
#include "GameEngine/Components/Animation/ChangeAnimationEvent.h"
#include "GameEngine/Components/Component.h"
#include "GameEngine/Components/ReadAnimationInfo.h"
#include "MasterSkeletonData.h"
#include "Math/Rotation.h"
#include "PlayDirection.h"
#include "SlaveSkeletonData.h"
#include "StateMachine.h"

namespace common
{
class Trasnform;
}  // namespace common

namespace GameEngine
{
class Mesh;
class Model;
class File;

namespace Components
{
class RendererComponent;

DECLARE_COMPONENT(Animator)
{
public:
    std::string montionJointName;
    std::string startupAnimationClipName;
    std::vector<ReadAnimationInfo> animationClips;
    JointGroups jointGroups_;

public:
    // clang-format off
    BEGIN_FIELDS()
        FIELD_STRING(montionJointName)
        FIELD_STRING(startupAnimationClipName)
        FIELD_VECTOR_OF_ANIMATION_CLIPS(animationClips)
        // jointGroups_
    END_FIELDS()
    // clang-format on
public:
    using AnimationInfoClips = std::unordered_map<std::string, AnimationClipInfo, StringViewHash, std::equal_to<>>;

    enum class AnimationChangeType
    {
        smooth,
        direct
    };

    Animator(ComponentContext&, GameObject&);
    void CleanUp() override;
    void ReqisterFunctions() override;
    void Reload() override;

    void Update();
    void AddAnimationClip(const ReadAnimationInfo&);
    void AddAnimationClip(const std::string&, const GameEngine::File&,
                          AnimationClipInfo::PlayType       = AnimationClipInfo::PlayType::loop,
                          AnimationClipInfo::UseRootMontion = false);
    void AddAnimationClip(const std::string&, const Animation::AnimationClip&,
                          AnimationClipInfo::PlayType       = AnimationClipInfo::PlayType::loop,
                          AnimationClipInfo::UseRootMontion = false);
    Animator& SetAnimation(const std::string&);
    void ChangeAnimation(std::string_view, AnimationChangeType = AnimationChangeType::smooth,
                         PlayDirection = PlayDirection::forward, std::optional<std::string> = std::nullopt,
                         std::function<void()> = nullptr);

    void StopAnimation(std::optional<std::string> = std::nullopt);
    GraphicsApi::ID getPerPoseBufferId(const RendererComponent&) const;
    void setPlayOnceForAnimationClip(const std::string&);
    MaybeId SubscribeForAnimationFrame(std::string_view, std::function<void()>, Animation::FrameIndex);
    MaybeId SubscribeForAnimationFrame(std::string_view, std::function<void()>, float = -1);

    void UnSubscribeForAnimationFrame(IdType);

    Animation::Skeleton& getSkeleton();
    Animation::Joint* GetRootJoint();
    Animation::Joint* GetJoint(const std::string&);
    Animation::Joint* GetJoint(const Animation::JointId&);
    std::optional<std::pair<vec3, Rotation>> getWorldPosOfJoint(std::string_view) const;

    std::optional<uint32> subscribeForPoseBufferUpdate(std::function<void()>);
    void unSubscribeForPoseUpdateBuffer(uint32);

    AnimationClipInfo* getAnimationClipInfo(const std::string&);
    const AnimationInfoClips& getAnimationClips() const;
    std::vector<std::string> getCurrentAnimationName() const;

    void alignAnimations(const std::string&, const std::string&);

    bool isAnimationPlaying(const std::string&) const;

    std::optional<IdType> allocateIdForClip(const std::string&);
    void initAnimationClips();
    void clearAnimationClips();

public:
    float animationSpeed_;
    Pose pose;

    MasterSkeletonData masterSkeletonData;
    std::deque<SlaveSkeletonData> slaveSkeletonData;
    std::unordered_map<const RendererComponent*, SkeletonData*> skeletonDataView;

protected:
    void updateShaderBuffers();
    void GetSkeletonAndAnimations();
    RendererComponent* resolveMasterRendererComponent();
    void initMasterSkeletonData();
    void initSlavesSkeletonsData();
    void jointsGrupping();

    void applyPoseToJoints(Animation::Joint&, const mat4&);
    void applyPoseToJoints();
    void initAnimationClips(const Model&);
    void printSkeleton(const Animation::Joint&, const std::string& = "");
    void handleEvent(const ChangeAnimationEvent&);

protected:
    StateMachine machine_;

    AnimationInfoClips animationClipInfo_;

    std::unordered_map<IdType, std::vector<AnimationClipInfo::Subscription>*> animationClipInfoSubscriptions_;

    Utils::IdPool animationEndIdPool_;
    Utils::IdPool animationClipInfoByIdPool_;

    RendererComponent* masterRendererComponent_{};
    JointGroupsIds jointGroupsIds_;

    Animation::Joint* montionJoint_;

    std::vector<RendererComponent*> rendererComponents_;

    struct ActiveAnimation
    {
        std::string clipName;
    };

    std::unordered_map<std::string, ActiveAnimation> activeAnimations_;

public:
    void read(const TreeNode&) override;
    void write(TreeNode&) const override;
};
}  // namespace Components
}  // namespace GameEngine
