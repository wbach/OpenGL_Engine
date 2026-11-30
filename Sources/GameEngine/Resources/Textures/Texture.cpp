#include "Texture.h"

#include <Containers/Variant.h>
#include <Logger/Log.h>
#include <Utils/Utils.h>

#include <Utils/FileSystem/FileSystemUtils.hpp>
#include <algorithm>
namespace GameEngine
{
float GetTextureXOffset(uint32 textureIndex, uint32 numberOfRows)
{
    auto column = textureIndex % numberOfRows;
    return static_cast<float>(column) / static_cast<float>(numberOfRows);
}
float GetTextureYOffset(uint32 textureIndex, uint32 numberOfRows)
{
    auto row = textureIndex / numberOfRows;
    return static_cast<float>(row) / static_cast<float>(numberOfRows);
}
vec2 GetTextureOffset(uint32 textureIndex, uint32 numberOfRows)
{
    return vec2(GetTextureXOffset(textureIndex, numberOfRows), GetTextureYOffset(textureIndex, numberOfRows));
}

Texture::Texture(GraphicsApi::IGraphicsApi& graphicsApi, const TextureParameters& textureParamters)
    : graphicsApi_(graphicsApi)
    , textureParamters_(textureParamters)
    , size_(0)
    , numberOfRows_(1)
{
}

Texture::Texture(GraphicsApi::IGraphicsApi& graphicsApi, const TextureParameters& textureParamters, const GraphicsApi::ID& id)
    : graphicsApi_(graphicsApi)
    , textureParamters_(textureParamters)
    , size_(0)
    , numberOfRows_(1)
{
    graphicsObjectId_ = id;
}

Texture::Texture(GraphicsApi::IGraphicsApi& graphicsApi, const TextureParameters& textureParamters, const vec2ui& size,
                 const std::optional<FileHandle>& file)
    : graphicsApi_(graphicsApi)
    , textureParamters_(textureParamters)
    , file_(file)
    , size_(size)
    , numberOfRows_(1)
{
    if (file_)
    {
        auto baseName = std::visit(
            visitor{[](const MemoryFile& m) { return m.name; }, [](const File& file) { return file.GetBaseName(); }}, *file_);

        auto rows = GetNumberOfRowsBasedOnTextureFileName(baseName);
        if (rows)
        {
            numberOfRows_ = *rows;
        }
    }
}
Texture::~Texture()
{
    ReleaseGpuPass();
}
void Texture::GpuLoadingPass()
{
}
void Texture::ReleaseGpuPass()
{
    if (not graphicsObjectId_)
        return;

    graphicsApi_.DeleteObject(*graphicsObjectId_);
    GpuObject::ReleaseGpuPass();
}
std::optional<uint32> Texture::GetNumberOfRowsBasedOnTextureFileName(const std::string& file) const
{
    auto cfile = file;
    std::replace(cfile.begin(), cfile.end(), '\\', '/');
    auto v        = Utils::SplitString(cfile, '/');
    auto filename = v.empty() ? cfile : v.back().substr(0, v.back().find_last_of('.'));

    auto rowsPos = filename.find("_rows_");

    if (rowsPos != std::string::npos)
    {
        auto rows = filename.substr(rowsPos + 6);
        if (not rows.empty())
        {
            return std::stoi(rows);
        }
    }

    return std::nullopt;
}
void Texture::SetFile(const FileHandle& file)
{
    file_ = file;
}
uint32 Texture::getNumberOfRows() const
{
    return numberOfRows_;
}
const TextureParameters& Texture::getTextureParameters() const
{
    return textureParamters_;
}
std::optional<uint64_t> Texture::GetBindlessHandle(IdType)
{
    if (graphicsObjectId_ == std::nullopt)
    {
        LOG_ERROR << "Texture is not loaded to GPU. Cannot get bindless handle.";
        return std::nullopt;
    }
    return graphicsApi_.GetBindlessHandle(*graphicsObjectId_);
}
}  // namespace GameEngine
