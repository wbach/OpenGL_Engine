#pragma once
#include <Types.h>

#include "../../ConfigurationParam.h"
#include "WaterType.h"

namespace GameEngine
{
namespace Params
{
struct ENGINE_API Water
{
    Water();
    ConfigurationParam<WaterType> type;
    ConfigurationParam<float> renderDistance;
    ConfigurationParam<vec2ui> waterReflectionResolution;
    ConfigurationParam<vec2ui> waterRefractionResolution;
};
}  // namespace Params
}  // namespace GameEngine
