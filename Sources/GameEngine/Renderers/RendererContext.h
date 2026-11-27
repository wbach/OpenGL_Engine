#pragma once
#include <GraphicsApi/IGraphicsApi.h>
#include <Types.h>

#include "GameEngine/Time/GameTimeContext.h"

#include "magic_enum/magic_enum.hpp"

namespace Utils
{
class MeasurementHandler;
}  // namespace Utils

namespace GameEngine
{
struct GameTimeContext;
class Scene;
class Projection;
class PostprocessFrameBuffer;
class Frustrum;
class GeneralTexture;
class IGpuResourceLoader;
class ICamera;

enum class SharedTextures
{
    ssao,
    skyTexture,
    lightShafts,
    shadowCascade0,
    shadowCascade1,
    shadowCascade2,
    shadowCascade3
};

struct RendererContext
{
    RendererContext(Frustrum& frustrum, GraphicsApi::IGraphicsApi& api, IGpuResourceLoader& gpuLoader,
                    Utils::MeasurementHandler& measurmentHandler, const GameTimeContext& time)
        : frustrum_(frustrum)
        , graphicsApi_(api)
        , gpuLoader_(gpuLoader)
        , measurmentHandler_(measurmentHandler)
        , time_(time)
        , scene_(nullptr)
        , camera_(nullptr)
        , fogColor_(0.8f, 0.8f, 0.8f)
    {
        sharedTextures.resize(magic_enum::enum_count<SharedTextures>());
    }
    Frustrum& frustrum_;
    GraphicsApi::IGraphicsApi& graphicsApi_;
    IGpuResourceLoader& gpuLoader_;
    Utils::MeasurementHandler& measurmentHandler_;
    const GameTimeContext& time_;
    Scene* scene_;
    ICamera* camera_;
    vec3 fogColor_;

    std::vector<GraphicsApi::ID> sharedTextures;
};
}  // namespace GameEngine
