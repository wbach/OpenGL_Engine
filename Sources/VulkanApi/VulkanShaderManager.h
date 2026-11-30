#pragma once

#include <Types.h>
#include <vulkan/vulkan.h>

#include <filesystem>

#include "GraphicsApi/GraphicsApiDef.h"
#include "GraphicsApi/ShaderProgramType.h"
#include "VulkanApi/VulkanContext.hpp"
#include "VulkanProgram.h"

namespace GraphicsApi::Vulkan
{
class VulkanShaderManager
{
public:
    explicit VulkanShaderManager(VulkanContext& vkContext);

    void SetShadersFilesLocations(const std::filesystem::path& path);
    ID Create(ShaderProgramType type);
    void Delete(IdType);

private:
    VulkanContext& vkContext_;
    std::filesystem::path shadersFileLocation_;
};
}  // namespace GraphicsApi::Vulkan
