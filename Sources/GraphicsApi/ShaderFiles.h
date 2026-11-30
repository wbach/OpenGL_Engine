#pragma once
#include <string>

#include "Containers/BidirectionalUnorderedMap.h"
#include "ShaderTypes.h"

namespace GraphicsApi
{
typedef std::unordered_map<GraphicsApi::ShaderType, std::string> ShadersFiles;
}  // namespace GraphicsApi
