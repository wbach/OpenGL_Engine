#pragma once
#include <string>

#include "VariableType.h"

namespace GraphicsApi
{
struct ShaderBufferVariable
{
    VariableType type;
    std::string name;
};
}  // namespace GraphicsApi
