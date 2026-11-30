
#pragma once
#include <Types.h>

#include <list>
#include <unordered_map>

#include "GraphicsApi/IGraphicsApi.h"
#include "IShaderProgram.h"
#include "Utils/Utils.h"

namespace GameEngine
{
class ShaderProgram : public IShaderProgram
{
public:
    ShaderProgram(GraphicsApi::IGraphicsApi&, GraphicsApi::ShaderProgramType);
    virtual ~ShaderProgram();

    void Init() override;
    void Reload() override;
    void Clear() override;
    bool IsReady() const override;
    void Start() const override;
    void Stop() const override;

private:
    GraphicsApi::IGraphicsApi& graphicsApi_;
    GraphicsApi::ID programID_;
    GraphicsApi::ShaderProgramType shaderType_;
};
}  // namespace GameEngine
