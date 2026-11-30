#pragma once
#include <Types.h>

#include <optional>

#include "HeightPainter.h"

namespace GameEngine
{
class FlattenHeightPainter : public HeightPainter
{
public:
    FlattenHeightPainter(TerrainPainter::Dependencies&&, std::unique_ptr<IBrush>);
    ~FlattenHeightPainter() override;

    void Apply(Texture& texture, const vec2ui& paintedPoint, const Influance& influancePoint,
               Utils::Time::DeltaTime deltaTime) override;

private:
    IdType keySubId;
    std::optional<float> firstHeight;
};
}  // namespace GameEngine
