#pragma once
#include "Core/Serialization/TreeNode.h"
#include "EngineApi.h"

namespace Utils
{
namespace Xml
{
ENGINE_API void Write(const std::filesystem::path&, const TreeNode&);
ENGINE_API std::string Write(const TreeNode&);
}  // namespace Xml
}  // namespace Utils
