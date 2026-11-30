#pragma once
#include <Core/Image/Image.h>

#include <string>

namespace GameEngine
{
namespace GUI
{
struct TextureData
{
    std::string name;
    Utils::Image image;
};
}  // namespace GUI
}  // namespace GameEngine
