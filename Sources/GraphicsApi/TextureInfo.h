#pragma once
#include <Types.h>

#include "BufferParamters.h"
#include "TextureParamters.h"

namespace GraphicsApi
{
struct TextureInfo
{
    uint32 id{0};
    vec3ui size{0, 0, 0};
    uint32 layers{1};
    TextureType textureType{TextureType::U8_RGBA};
    TextureFilter textureFilter{TextureFilter::LINEAR};
    TextureMipmap textureMipmap{TextureMipmap::NONE};
    uint64 bindlessHandle{0};
};
}  // namespace GraphicsApi
