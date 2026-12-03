#pragma once
#include <GraphicsApi/IGraphicsApi.h>

#include "GameEngine/Renderers/IRenderer.h"
#include "GameEngine/Shaders/ShaderProgram.h"
#include "TerrainMeshRenderer.h"

namespace GameEngine
{
struct RendererContext;

class ConcreteTerrainMeshRenderer : public IRenderer
{
public:
    ConcreteTerrainMeshRenderer(RendererContext& context);
    ~ConcreteTerrainMeshRenderer();

    void init() override;
    void subscribe(GameObject&) override;
    void unSubscribe(GameObject&) override;
    void unSubscribe(const Components::IComponent&) override;
    void reloadShaders() override;
    void render() override;
    void cleanUp() override;

private:
    RendererContext& context_;
    TerrainMeshRenderer terrainMeshRenderer_;
    MeasurementValue* measurementValue_;
    ShaderProgram shader_;
};
}  // namespace GameEngine
