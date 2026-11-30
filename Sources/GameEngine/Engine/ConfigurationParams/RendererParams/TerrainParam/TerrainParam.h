#pragma once
#include "GameEngine/Engine/ConfigurationParams/ConfigurationParam.h"
#include "TerrainType.h"

namespace GameEngine
{
namespace Params
{
struct ENGINE_API Terrain
{
    Terrain();
    TerrainType terrainType = TerrainType::Mesh;
    ConfigurationParam<uint32> resolutionDivideFactor;
    ConfigurationParam<uint32> meshPartsCount;
};
}  // namespace Params
}  // namespace GameEngine
