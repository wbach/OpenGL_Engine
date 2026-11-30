#pragma once
#include <GraphicsApi/TextureParamters.h>
#include <Types.h>

#include <optional>

#include "DataStorePolicy.h"
#include "Textures/TextureFlip.h"

namespace GameEngine
{
enum class TextureLoadType
{
    AddToGpuPass,
    Immediately,
    None
};

struct TextureParameters
{
    TextureFlip flipMode{TextureFlip::NONE};
    TextureLoadType loadType{TextureLoadType::AddToGpuPass};
    std::optional<vec2ui> sizeLimit{std::nullopt};
    DataStorePolicy dataStorePolicy{DataStorePolicy::ToRelease};
    GraphicsApi::TextureFilter filter{GraphicsApi::TextureFilter::NEAREST};
    GraphicsApi::TextureMipmap mimap{GraphicsApi::TextureMipmap::NONE};
};
typedef vec2ui TextureSize;
typedef void* RawData;
}  // namespace GameEngine
