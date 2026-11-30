#include "OpenGLApi.h"

#include <GL/gl.h>
#include <GL/glew.h>
#include <Image/ImageUtils.h>
#include <Containers/Variant.h>

#include <Utils/FileSystem/FileSystemUtils.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <optional>
#include <vector>

#include "GlFrameBuffer.h"
#include "GraphicsApi/BufferParamters.h"
#include "GraphicsApi/IGraphicsApi.h"
#include "GraphicsApi/MeshRawData.h"
#include "GraphicsApi/ShaderStorageFlags.h"
#include "GraphicsApi/TextureInfo.h"
#include "Containers/IdPool.h"
#include "Image/Image.h"
#include "Logger/Log.h"
#include "OpenGLApi/DefaultFrameBuffer.h"
#include "OpenGLUtils.h"
#include "SDL2/SDLOpenGL.h"
#include <Types.h>
#include "magic_enum/magic_enum.hpp"

#if defined(_WIN32)
#define GL_APIENTRY __stdcall
#else
#define GL_APIENTRY
#endif

enum class ObjectType
{
    TEXTURE_2D,
    TEXTURE_2D_ARRAY,
    TEXTURE_CUBE_MAP,
    FRAME_BUFFER,
    RENDER_BUFFER,
    SHADER_PROGRAM,
    MESH
};

namespace OpenGLApi
{
namespace
{
std::unordered_map<uint32, ObjectType> createdObjectIds;
std::unordered_map<uint32, int64> allocatedTextureBytes;
std::unordered_map<GraphicsApi::ShaderType, uint32> shaderTypeMap_;
std::unordered_map<GraphicsApi::TextureFilter, GLfloat> textureFilterMap_;
std::unordered_map<GraphicsApi::TextureAccess, uint32> textureAccessMap_;
std::unordered_map<GraphicsApi::RenderType, uint32> renderTypeMap_;

GraphicsApi::TextureInfo defaultTextureInfo;

struct TextTypeParams
{
    GLenum target        = GL_TEXTURE_2D;
    GLenum dataType      = GL_FLOAT;
    GLint internalFormat = GL_RGBA8;
    GLenum format        = GL_RGBA;
};

TextTypeParams GetTextureTypeParams(GraphicsApi::TextureType type)
{
    TextTypeParams params;

    if (type == GraphicsApi::TextureType::FLOAT_BUFFER_2D || type == GraphicsApi::TextureType::FLOAT_TEXTURE_2D ||
        type == GraphicsApi::TextureType::DEPTH_BUFFER_2D)
    {
        params.dataType = GL_FLOAT;
        if (type == GraphicsApi::TextureType::DEPTH_BUFFER_2D)
        {
            params.internalFormat = GL_DEPTH_COMPONENT32F;
            params.format         = GL_DEPTH_COMPONENT;
        }
        else
        {
            params.internalFormat = GL_RGBA16F;
        }
    }
    else if (type == GraphicsApi::TextureType::FLOAT_TEXTURE_1D)
    {
        params.format         = GL_RED;
        params.dataType       = GL_FLOAT;
        params.internalFormat = GL_R32F;
    }
    else if (type == GraphicsApi::TextureType::U8_RGBA)
    {
        params.format         = GL_RGBA;
        params.dataType       = GL_UNSIGNED_BYTE;
        params.internalFormat = GL_RGBA8;
    }
    else if (type == GraphicsApi::TextureType::U16_RED)
    {
        params.format         = GL_RED;
        params.dataType       = GL_UNSIGNED_SHORT;
        params.internalFormat = GL_R16;
    }
    else if (type == GraphicsApi::TextureType::U16_RG)
    {
        params.format         = GL_RG;
        params.dataType       = GL_UNSIGNED_SHORT;
        params.internalFormat = GL_RG16;
    }
    else if (type == GraphicsApi::TextureType::U16_RGBA)
    {
        params.format         = GL_RGBA;
        params.dataType       = GL_UNSIGNED_SHORT;
        params.internalFormat = GL_RGBA16;
    }
    else if (type == GraphicsApi::TextureType::FLOAT_TEXTURE_3D)
    {
        params.format         = GL_RGB;
        params.dataType       = GL_FLOAT;
        params.internalFormat = GL_RGB32F;
    }
    else if (type == GraphicsApi::TextureType::FLOAT_TEXTURE_4D)
    {
        params.format         = GL_RGBA;
        params.dataType       = GL_FLOAT;
        params.internalFormat = GL_RGBA32F;
    }
    return params;
}

size_t GetBytesPerPixel(GraphicsApi::TextureType type)
{
    switch (type)
    {
        case GraphicsApi::TextureType::U8_RGBA:
            return 4;
        case GraphicsApi::TextureType::FLOAT_TEXTURE_1D:
            return 4;

        case GraphicsApi::TextureType::FLOAT_TEXTURE_2D:
            return 8;

        case GraphicsApi::TextureType::FLOAT_TEXTURE_3D:
            return 12;

        case GraphicsApi::TextureType::FLOAT_TEXTURE_4D:
            return 16;

        case GraphicsApi::TextureType::FLOAT_BUFFER_2D:
            return 16;

        case GraphicsApi::TextureType::DEPTH_BUFFER_2D:
        case GraphicsApi::TextureType::SHADOW_MAP:
            return 4;

        default:
            LOG_ERROR << "Unknown texture type for size calculation: " << static_cast<int>(type);
            return 4;
    }
}
void GL_APIENTRY OpenGLDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei /*length*/,
                                     const GLchar* message, const void* /*userParam*/)
{
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION)
        return;

    LOG_ERROR << "[OpenGL]";
    LOG_ERROR << "Message: " << message;
    LOG_ERROR << "ID: " << id;

    auto getSourceString = [](GLenum source) -> std::string
    {
        switch (source)
        {
            case GL_DEBUG_SOURCE_API:
                return "API";
            case GL_DEBUG_SOURCE_WINDOW_SYSTEM:
                return "Window System";
            case GL_DEBUG_SOURCE_SHADER_COMPILER:
                return "Shader Compiler";
            case GL_DEBUG_SOURCE_THIRD_PARTY:
                return "Third Party";
            case GL_DEBUG_SOURCE_APPLICATION:
                return "Application";
            default:
                return "Other";
        }
    };

    auto getTypeString = [](GLenum type) -> std::string
    {
        switch (type)
        {
            case GL_DEBUG_TYPE_ERROR:
                return "Error";
            case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
                return "Deprecated Behaviour";
            case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
                return "Undefined Behaviour";
            case GL_DEBUG_TYPE_PORTABILITY:
                return "Portability";
            case GL_DEBUG_TYPE_PERFORMANCE:
                return "Performance";
            default:
                return "Other";
        }
    };

    auto getSeverityString = [](GLenum severity) -> std::string
    {
        switch (severity)
        {
            case GL_DEBUG_SEVERITY_HIGH:
                return "HIGH";
            case GL_DEBUG_SEVERITY_MEDIUM:
                return "MEDIUM";
            case GL_DEBUG_SEVERITY_LOW:
                return "LOW";
            default:
                return "NOTIFICATION";
        }
    };

    LOG_ERROR << "Source: " << getSourceString(source);
    LOG_ERROR << "Type: " << getTypeString(type);
    LOG_ERROR << "Severity: " << getSeverityString(severity);
}

}  // namespace

struct ShaderBuffer
{
    uint32 glId;
    bool isInGpu;
    uint32 bufferSize;
    uint32 bindLocation;
    uint32 type;
};

struct OpenGLApi::Pimpl
{
    Pimpl()
        : shaderManager_(idPool_)
    {
    }
    GLint maxPatchVertices_ = 0;
    IdPool idPool_;
    ShaderManager shaderManager_;

    Utils::IdPool shaderBufferIdPool_;
    std::unordered_map<IdType, ShaderBuffer> shaderBuffers_;

    std::unordered_map<uint32, GraphicsApi::TextureInfo> textureInfos_;
    std::vector<std::unique_ptr<IFrameBuffer>> frameBuffers_;

    std::unordered_map<uint64, ObjectType> createdGraphicsObjects_;

    std::unordered_map<uint32, DebugNormalMesh> debugNormalsMesh_;
};

OpenGLMesh Convert(const Vao& v)
{
    OpenGLMesh mesh;
    mesh.vao          = v.vao;
    mesh.vbos         = v.vbos;
    mesh.attributes   = v.attributes;
    mesh.vertexCount  = static_cast<GLsizei>(v.size);
    mesh.useIndiecies = v.useIndicies;
    mesh.sizeInBytes  = v.sizeInBytes;
    return mesh;
}
OpenGLApi::OpenGLApi()
    : OpenGLApi(std::make_unique<SdlOpenGlApi>())
{
}
OpenGLApi::OpenGLApi(std::unique_ptr<GraphicsApi::IWindowApi> windowApi)
    : windowApi_(std::move(windowApi))
    , bgColor_(0)
    , quad_()
    , quadTs_(true)
    , polygonMode_(true)
    , useLowGLversion_(false)
{
    impl_ = std::make_unique<Pimpl>();

    textureFilterMap_ = {{GraphicsApi::TextureFilter::LINEAR, GL_LINEAR}, {GraphicsApi::TextureFilter::NEAREST, GL_NEAREST}};

    renderTypeMap_ = {{GraphicsApi::RenderType::PATCHES, GL_PATCHES},
                      {GraphicsApi::RenderType::POINTS, GL_POINTS},
                      {GraphicsApi::RenderType::LINES, GL_LINES},
                      {GraphicsApi::RenderType::TRIAGNLE_STRIP, GL_TRIANGLE_STRIP},
                      {GraphicsApi::RenderType::TRIANGLES, GL_TRIANGLES}};

    textureAccessMap_ = {{GraphicsApi::TextureAccess::WRITE_ONLY, GL_WRITE_ONLY}};

    for (auto& b : bindedShaderBuffers_)
    {
        b = 0;
    }
}

OpenGLApi::~OpenGLApi()
{
}

void GetInfoAndPrint(const std::string& str, GLenum i)
{
    int info{0};
    glGetIntegerv(i, &info);
    LOG_DEBUG << str << " : " << info;
}

void OpenGLApi::Init()
{
    LOG_DEBUG << "Init openGLApi";

    const GLubyte* ver = glGetString(GL_VERSION);
    if (!ver)
    {
        LOG_ERROR << "GL context not ready yet!";
        return;
    }
    LOG_DEBUG << "GL context ready: " << ver;

    glewExperimental      = GL_TRUE;
    auto glew_init_result = glewInit();

    if (glew_init_result != GLEW_OK)
    {
        std::string err(reinterpret_cast<char const*>(glewGetErrorString(glew_init_result)));
        GLenum glErr = glGetError();
        LOG_WARN << "Glew init error : " << err << " 0x" << std::hex << glErr;
    }

    LOG_DEBUG << "GLEW version: " << glewGetString(GLEW_VERSION) << "\n";

    quad_.Init();
    quadTs_.Init();

    glGetIntegerv(GL_MAJOR_VERSION, &openGLVersion_.x);
    glGetIntegerv(GL_MINOR_VERSION, &openGLVersion_.y);

    if (openGLVersion_.x < 4)
    {
        useLowGLversion_ = true;
        impl_->shaderManager_.UseDeprectedShaders();
    }

    glPolygonOffset(1, 1);

    impl_->frameBuffers_.push_back(std::make_unique<DefaultFrameBuffer>(windowApi_->GetWindowSize()));

    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(OpenGLDebugCallback, 0);
    LOG_DEBUG << "Init done.";
}
void OpenGLApi::EndFrame()
{
    if (windowApi_)
        windowApi_->UpdateWindow();
}
void OpenGLApi::SetShadersFilesLocations(const std::filesystem::path& path)
{
    impl_->shaderManager_.SetShadersFilesLocations(path);
}
void OpenGLApi::SetShaderQuaility(GraphicsApi::ShaderQuaility q)
{
    impl_->shaderManager_.SetShaderQuaility(q);
}
void OpenGLApi::CreateContext()
{
    windowApi_->CreateContext();
}
void OpenGLApi::DeleteContext()
{
    ClearRest();
    windowApi_->DeleteContext();
}
void OpenGLApi::PrintVersion()
{
    std::string ver(reinterpret_cast<char const*>(glGetString(GL_VERSION)));
    LOG_DEBUG << "GL version: " << ver;

    std::string glslver(reinterpret_cast<char const*>(glGetString(GL_SHADING_LANGUAGE_VERSION)));
    LOG_DEBUG << "GLSL version: " << glslver;

    if (not useLowGLversion_)
    {
        glGetIntegerv(GL_MAX_PATCH_VERTICES, &impl_->maxPatchVertices_);
        LOG_DEBUG << "Max supported patch vertices :" << impl_->maxPatchVertices_;

        if (impl_->maxPatchVertices_)
        {
            glPatchParameteri(GL_PATCH_VERTICES, 3);
        }
    }

    GetInfoAndPrint("GL_MAX_GEOMETRY_OUTPUT_VERTICES", GL_MAX_GEOMETRY_OUTPUT_VERTICES);
    GetInfoAndPrint("GL_MAX_GEOMETRY_UNIFORM_BLOCKS", GL_MAX_GEOMETRY_UNIFORM_BLOCKS);
    GetInfoAndPrint("GL_MAX_GEOMETRY_SHADER_INVOCATIONS", GL_MAX_GEOMETRY_SHADER_INVOCATIONS);
    GetInfoAndPrint("GL_MAX_UNIFORM_BUFFER_BINDINGS", GL_MAX_UNIFORM_BUFFER_BINDINGS);
    GetInfoAndPrint("GL_MAX_UNIFORM_BLOCK_SIZE", GL_MAX_UNIFORM_BLOCK_SIZE);
    GetInfoAndPrint("GL_MAX_SHADER_STORAGE_BLOCK_SIZE", GL_MAX_SHADER_STORAGE_BLOCK_SIZE);
    GetInfoAndPrint("GL_MAX_TEXTURE_SIZE", GL_MAX_TEXTURE_SIZE);
    GetInfoAndPrint("GL_MAX_TEXTURE_BUFFER_SIZE", GL_MAX_TEXTURE_BUFFER_SIZE);
    GetInfoAndPrint("GL_ACTIVE_ATTRIBUTE_MAX_LENGTH", GL_ACTIVE_ATTRIBUTE_MAX_LENGTH);
    GetInfoAndPrint("GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS", GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
    GetInfoAndPrint("GL_MAX_COLOR_ATTACHMENTS", GL_MAX_COLOR_ATTACHMENTS);
    GetInfoAndPrint("GL_MAX_COLOR_TEXTURE_SAMPLES", GL_MAX_COLOR_TEXTURE_SAMPLES);
}

std::vector<GraphicsApi::RendererType> OpenGLApi::GetSupportedRenderers() const
{
    return {GraphicsApi::RendererType::SIMPLE, GraphicsApi::RendererType::FULL};
}

bool OpenGLApi::IsTesselationSupported() const
{
    return impl_->maxPatchVertices_ > 0;
}
GraphicsApi::IWindowApi& OpenGLApi::GetWindowApi()
{
    return *windowApi_;
}
void OpenGLApi::PrepareFrame()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(bgColor_.value.x, bgColor_.value.y, bgColor_.value.z, bgColor_.value.w);

    auto errorString = GetGlError();

    if (not errorString.empty())
    {
        LOG_ERROR << errorString;
    }
}
void OpenGLApi::SetDefaultTarget()
{
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
}
void OpenGLApi::SetBackgroundColor(const Color& color)
{
    bgColor_ = color;
}

const Color& OpenGLApi::GetBackgroundColor() const
{
    return bgColor_;
}
void OpenGLApi::EnableDepthTest()
{
    glEnable(GL_DEPTH_TEST);
}
void OpenGLApi::DisableDepthTest()
{
    glDisable(GL_DEPTH_TEST);
}
GraphicsApi::ID OpenGLApi::CreateShader(GraphicsApi::ShaderProgramType shaderType)
{
    auto id = impl_->shaderManager_.Create(shaderType);

    if (not id)
        return {};

    createdObjectIds.insert({*id, ObjectType::SHADER_PROGRAM});
    return id;
}
void OpenGLApi::DeleteShader(uint32 id)
{
    impl_->shaderManager_.DeleteShader(id);
}
void OpenGLApi::ClearRest()
{
    if (not impl_->shaderBuffers_.empty())
    {
        LOG_WARN << "Some shaders buffers left : " << impl_->shaderBuffers_.size();
    }

    for (auto& [_, buffer] : impl_->shaderBuffers_)
    {
        if (buffer.isInGpu)
            glDeleteBuffers(1, &buffer.glId);
    }
    impl_->shaderBuffers_.clear();

    std::vector<uint32> objectsToRemove;

    if (not createdObjectIds.empty())
    {
        LOG_WARN << "Some created objects left : " << createdObjectIds.size();
    }

    for (auto iter = createdObjectIds.begin(); iter != createdObjectIds.end(); iter++)
    {
        objectsToRemove.push_back(iter->first);
        LOG_WARN << "Left object of type : " << magic_enum::enum_name(iter->second);
    }

    for (auto& id : objectsToRemove)
    {
        DeleteObject(id);
    }

    createdObjectIds.clear();
}
void OpenGLApi::LoadViewMatrix(const mat4& viewMatrix)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(&viewMatrix[0][0]);
}
void OpenGLApi::LoadProjectionMatrix(const mat4& projectionMatrix)
{
    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(&projectionMatrix[0][0]);
}
void OpenGLApi::DrawLine(const vec3& color, const vec3& from, const vec3& to)
{
    glColor3f(color.x, color.y, color.z);
    glBegin(GL_LINES);
    glVertex3f(from.x, from.y, from.z);
    glVertex3f(to.x, to.y, to.z);
    glEnd();
}

mat4 OpenGLApi::PrepareMatrixToLoad(const mat4& m)
{
    return m;
}

std::vector<uint8> OpenGLApi::GetTextureData(uint32 id) const
{
    auto iter = impl_->textureInfos_.find(id);

    if (iter == impl_->textureInfos_.end())
    {
        return {};
    }

    const auto& textureInfo = iter->second;
    auto params             = GetTextureTypeParams(textureInfo.textureType);

    GLenum target      = (textureInfo.layers > 1) ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;
    size_t totalPixels = static_cast<size_t>(textureInfo.size.x) * textureInfo.size.y * textureInfo.layers;

    BindTexture(id);

    return ExtractTextureData(target, params.format, params.dataType, totalPixels);
}

std::vector<uint8> OpenGLApi::ExtractTextureData(GLenum target, GLenum format, GLenum dataType, size_t totalPixels) const
{
    std::vector<uint8> data;
    if (dataType == GL_UNSIGNED_BYTE && format == GL_RGBA)
    {
        data.resize(4 * totalPixels);
        glGetTexImage(target, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    }
    else if (dataType == GL_FLOAT && format == GL_RGBA)
    {
        data.resize(4 * totalPixels);
        std::vector<float> floatdata(4 * totalPixels);
        glGetTexImage(target, 0, GL_RGBA, GL_FLOAT, floatdata.data());

        std::transform(floatdata.begin(), floatdata.end(), data.begin(),
                       [](float f) { return static_cast<uint8>(std::clamp(f * 255.f, 0.f, 255.f)); });
    }
    else if (dataType == GL_FLOAT && format == GL_RGB)
    {
        data.reserve(4 * totalPixels);
        std::vector<float> floatdata(3 * totalPixels);
        glGetTexImage(target, 0, GL_RGB, GL_FLOAT, floatdata.data());

        for (size_t i = 0; i < floatdata.size(); i += 3)
        {
            data.push_back(static_cast<uint8>(std::clamp(floatdata[i] * 255.f, 0.f, 255.f)));
            data.push_back(static_cast<uint8>(std::clamp(floatdata[i + 1] * 255.f, 0.f, 255.f)));
            data.push_back(static_cast<uint8>(std::clamp(floatdata[i + 2] * 255.f, 0.f, 255.f)));
            data.push_back(255);
        }
    }
    else if (dataType == GL_FLOAT && format == GL_RED)
    {
        data.reserve(4 * totalPixels);
        std::vector<float> floatdata(totalPixels);
        glGetTexImage(target, 0, GL_RED, GL_FLOAT, floatdata.data());

        for (auto& f : floatdata)
        {
            auto value = static_cast<uint8>(std::clamp(f * 255.f, 0.f, 255.f));
            data.push_back(value);
            data.push_back(value);
            data.push_back(value);
            data.push_back(255);
        }
    }

    return data;
}

const GraphicsApi::TextureInfo& OpenGLApi::GetTextureInfo(uint32 id) const
{
    auto iter = impl_->textureInfos_.find(id);
    if (iter != impl_->textureInfos_.end())
        return iter->second;

    return defaultTextureInfo;
}
GraphicsApi::TextureInfo* OpenGLApi::GetTextureInfo(uint32 id)
{
    auto iter = impl_->textureInfos_.find(id);
    if (iter != impl_->textureInfos_.end())
        return &iter->second;

    return nullptr;
}
void OpenGLApi::TakeSnapshot(const std::filesystem::path& path) const
{
    for (const auto& object : createdObjectIds)
    {
        switch (object.second)
        {
            case ObjectType::TEXTURE_2D:
            {
                if (impl_->textureInfos_.count(object.first) == 0)
                {
                    LOG_DEBUG << "Texture info not found. Id : " << object.first;
                }
                else
                {
                    TakeTextureSnapshot(object.first, GetTextureInfo(object.first), path);
                }
            }
            break;

            case ObjectType::TEXTURE_2D_ARRAY:
            {
                if (impl_->textureInfos_.count(object.first) != 0)
                {
                    TakeTextureArraySnapshot(object.first, GetTextureInfo(object.first), path);
                }
            }
            break;

            default:
                LOG_ERROR << magic_enum::enum_name(object.second) << " not implemented.";
                break;
        }
    }

    for (const auto& object : impl_->createdGraphicsObjects_)
    {
        switch (object.second)
        {
            case ObjectType::FRAME_BUFFER:
            {
                auto& frameBuffer = *impl_->frameBuffers_.at(object.first);
                TakeFrameBufferSnapshot(object.first, frameBuffer, path);
            }
            break;

            default:
                LOG_ERROR << "not implemented";
                break;
        }
    }
}

void OpenGLApi::TakeTextureSnapshot(uint32 id, const GraphicsApi::TextureInfo& textureInfo,
                                    const std::filesystem::path& path) const
{
    auto resultData = GetTextureData(id);

    const std::filesystem::path folderPath = path / "Textures2d";
    Utils::CreateDirectories(folderPath);

    std::string fileName = std::to_string(id) + ".png";
    Utils::SaveImage(resultData, textureInfo.size, folderPath / fileName);
}

void OpenGLApi::TakeTextureArraySnapshot(uint32 id, const GraphicsApi::TextureInfo& textureInfo,
                                         const std::filesystem::path& path) const
{
    auto resultData = GetTextureData(id);

    const auto fullPath = path / "TextureArrays" / std::to_string(id);
    Utils::CreateDirectories(fullPath);

    size_t layerSize = textureInfo.size.x * textureInfo.size.y * GetBytesPerPixel(textureInfo.textureType);
    size_t numLayers = textureInfo.layers;

    for (size_t layer = 0; layer < numLayers; ++layer)
    {
        std::vector<uint8> layerData(resultData.begin() + (layer * layerSize), resultData.begin() + ((layer + 1) * layerSize));

        auto fileName = "layer_" + std::to_string(layer) + ".png";
        Utils::SaveImage(layerData, textureInfo.size, (fullPath / fileName).string());
    }
    LOG_DEBUG << "Saved " << numLayers << " layers for texture array " << id;
}

void OpenGLApi::TakeFrameBufferSnapshot(uint32 id, IFrameBuffer& framebuffer, const std::filesystem::path& path) const
{
    const std::filesystem::path fullPath = path / "FrameBuffersTextures" / ("FrameBuffer_" + std::to_string(framebuffer.GetId()));

    Utils::CreateDirectories(fullPath);
    framebuffer.TakeSnapshot(fullPath);
}

GraphicsApi::IFrameBuffer& OpenGLApi::GetDefaultFrameBuffer()
{
    if (impl_->frameBuffers_.empty())
    {
        LOG_ERROR << "Framebuffers are empty ! Default frame buffer should be at front!";
    }
    return *impl_->frameBuffers_.front();
}

GraphicsApi::IFrameBuffer& OpenGLApi::CreateFrameBuffer(const std::vector<GraphicsApi::FrameBuffer::Attachment>& attachments)
{
    impl_->frameBuffers_.push_back(std::make_unique<FrameBuffer>(impl_->idPool_, attachments));
    LOG_DEBUG << impl_->frameBuffers_.back()->GetId();
    impl_->createdGraphicsObjects_.insert({impl_->frameBuffers_.back()->GetId(), ObjectType::FRAME_BUFFER});
    return *impl_->frameBuffers_.back();
}

void OpenGLApi::DeleteFrameBuffer(OpenGLApi::IFrameBuffer& framebuffer)
{
    LOG_DEBUG << framebuffer.GetId();
    framebuffer.CleanUp();

    auto& v = impl_->frameBuffers_;
    auto iter =
        std::find_if(v.begin(), v.end(), [id = framebuffer.GetId()](const auto& object) { return object->GetId() == id; });

    if (iter != v.end())
    {
        v.erase(iter);
    }
}

void OpenGLApi::CreateDebugNormalMesh(uint32 rid, const GraphicsApi::MeshRawData& meshRawData)
{
    if (not debugNormalMeshGeneration)
        return;

    if (meshRawData.tangents_.empty())
    {
        LOG_WARN << "Tangent data is emepty for " << rid;
    }

    if (not meshRawData.positions_.empty() and not meshRawData.normals_.empty())
    {
        DebugNormalMesh dm;
        dm.id_       = rid;
        dm.position_ = meshRawData.positions_;
        dm.normal_   = meshRawData.normals_;
        dm.tangent_  = meshRawData.tangents_;

        UpdateDebugNormalMeshBuffers(rid, dm);
    }
}

void OpenGLApi::UpdateDebugNormalMeshBuffers(uint32 rid, const DebugNormalMesh& dm)
{
    impl_->debugNormalsMesh_[rid] = dm;
    auto& current_dm              = impl_->debugNormalsMesh_[rid];

    if (not current_dm.id_)
    {
        current_dm.id_ = impl_->idPool_.ToUint(0);
        createdObjectIds.insert({*current_dm.id_, ObjectType::MESH});

        openGlMeshes_.insert({*current_dm.id_, {}});
        auto& mesh = openGlMeshes_.at(*current_dm.id_);

        VaoCreator vaoCreator;
        vaoCreator.SetSize(0);
        vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::POSITION, 3);
        vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::NORMAL, 3);
        vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::TANGENT, 3);
        mesh            = Convert(vaoCreator.Get());
        mesh.renderType = GraphicsApi::RenderType::POINTS;
    }

    if (current_dm.id_)
    {
        auto& obj                    = openGlMeshes_.at(*current_dm.id_);
        auto sizeInBytesBeforeUpdate = obj.sizeInBytes;
        obj.sizeInBytes              = 0;

        obj.vertexCount = static_cast<GLsizei>(current_dm.position_.size());

        glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::POSITION]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * current_dm.position_.size(), &current_dm.position_[0], GL_STREAM_DRAW);
        obj.sizeInBytes += sizeof(float) * current_dm.position_.size();

        glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::NORMAL]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * current_dm.normal_.size(), &current_dm.normal_[0], GL_STREAM_DRAW);
        obj.sizeInBytes += sizeof(float) * current_dm.normal_.size();

        glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::TANGENT]);
        glBufferData(GL_ARRAY_BUFFER, sizeof(float) * current_dm.tangent_.size(), &current_dm.tangent_[0], GL_STREAM_DRAW);
        obj.sizeInBytes += sizeof(float) * current_dm.tangent_.size();

        allocatedBytes(obj.sizeInBytes - sizeInBytesBeforeUpdate);
    }
}

void OpenGLApi::DeleteMesh(uint32 id)
{
    // /* LOG TO FIX*/  LOG_ERROR << ("openGlMeshes_ size  " + std::to_string(openGlMeshes_.size()));

    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;

    auto& mesh = iter->second;

    for (auto& vbo : mesh.vbos)
    {
        if (vbo.second != 0)
            glDeleteBuffers(1, &vbo.second);
    }
    allocatedBytes(-mesh.sizeInBytes);

    glDeleteVertexArrays(1, &mesh.vao);

    openGlMeshes_.erase(id);

    DeleteDebugNormalMesh(id);

    // /* LOG TO FIX*/  LOG_ERROR << ("erase openGlMeshes_ size  " + std::to_string(openGlMeshes_.size()));
}
void OpenGLApi::DeleteMesh(const std::vector<uint32>& ids)
{
    std::vector<GLuint> vbosToDelete;
    std::vector<GLuint> vaosToDelete;
    long long totalSizeFreed = 0;

    for (uint32 id : ids)
    {
        auto iter = openGlMeshes_.find(id);
        if (iter == openGlMeshes_.end())
            continue;

        auto& mesh = iter->second;

        for (auto& vbo : mesh.vbos)
        {
            if (vbo.second != 0)
                vbosToDelete.push_back(vbo.second);
        }

        if (mesh.vao != 0)
            vaosToDelete.push_back(mesh.vao);

        totalSizeFreed += mesh.sizeInBytes;

        openGlMeshes_.erase(iter);
    }

    DeleteDebugNormalMeshes(ids);

    if (not vbosToDelete.empty())
    {
        glDeleteBuffers(static_cast<GLsizei>(vbosToDelete.size()), vbosToDelete.data());
    }

    if (not vaosToDelete.empty())
    {
        glDeleteVertexArrays(static_cast<GLsizei>(vaosToDelete.size()), vaosToDelete.data());
    }

    allocatedBytes(-totalSizeFreed);
}

void OpenGLApi::DeleteDebugNormalMesh(uint32 id)
{
    auto iter = impl_->debugNormalsMesh_.find(id);
    if (iter == impl_->debugNormalsMesh_.end())
        return;

    auto& mesh = iter->second;

    if (mesh.id_)
    {
        auto iter = openGlMeshes_.find(*mesh.id_);
        if (iter != openGlMeshes_.end())
        {
            auto& glmesh = iter->second;

            for (auto& vbo : glmesh.vbos)
            {
                if (vbo.second != 0)
                    glDeleteBuffers(1, &vbo.second);
            }

            glDeleteVertexArrays(1, &glmesh.vao);
            openGlMeshes_.erase(id);
        }
    }

    if (iter->second.id_)
        createdObjectIds.erase(*iter->second.id_);
    impl_->debugNormalsMesh_.erase(id);
}

void OpenGLApi::DeleteDebugNormalMeshes(const std::vector<uint32>& ids)
{
    std::vector<GLuint> vbosToDelete;
    std::vector<GLuint> vaosToDelete;

    for (uint32 id : ids)
    {
        auto iterDebug = impl_->debugNormalsMesh_.find(id);
        if (iterDebug == impl_->debugNormalsMesh_.end())
            continue;

        auto& debugMesh = iterDebug->second;

        if (debugMesh.id_)
        {
            auto iterGL = openGlMeshes_.find(*debugMesh.id_);
            if (iterGL != openGlMeshes_.end())
            {
                auto& glmesh = iterGL->second;

                for (auto& vbo : glmesh.vbos)
                {
                    if (vbo.second != 0)
                        vbosToDelete.push_back(vbo.second);
                }

                if (glmesh.vao != 0)
                    vaosToDelete.push_back(glmesh.vao);

                openGlMeshes_.erase(iterGL);
            }
        }

        if (iterDebug->second.id_)
            createdObjectIds.erase(*iterDebug->second.id_);
        impl_->debugNormalsMesh_.erase(iterDebug);
    }

    if (not vbosToDelete.empty())
    {
        glDeleteBuffers(static_cast<GLsizei>(vbosToDelete.size()), vbosToDelete.data());
    }

    if (not vaosToDelete.empty())
    {
        glDeleteVertexArrays(static_cast<GLsizei>(vaosToDelete.size()), vaosToDelete.data());
    }
}

void OpenGLApi::UseShader(uint32 id)
{
    impl_->shaderManager_.UseShader(id);
}

GraphicsApi::ID OpenGLApi::CreateShaderBuffer(uint32 bindLocation, uint32 size, GraphicsApi::DrawFlag flag)
{
    GLenum usage = GL_STATIC_DRAW;
    if (flag == GraphicsApi::DrawFlag::Dynamic)
        usage = GL_DYNAMIC_DRAW;

    uint32 buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_UNIFORM_BUFFER, buffer);
    glBufferData(GL_UNIFORM_BUFFER, size, nullptr, usage);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);
    auto id = impl_->shaderBufferIdPool_.getId();
    impl_->shaderBuffers_.insert({id, ShaderBuffer{buffer, true, size, bindLocation, GL_UNIFORM_BUFFER}});
    return id;
}

GraphicsApi::ID OpenGLApi::CreateShaderStorageBuffer(uint32 bindLocation, uint32 size, GraphicsApi::DrawFlag flag)
{
    GLenum usage = GL_STATIC_DRAW;
    if (flag == GraphicsApi::DrawFlag::Dynamic)
        usage = GL_DYNAMIC_DRAW;

    uint32 buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, nullptr, usage);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    auto id = impl_->shaderBufferIdPool_.getId();
    impl_->shaderBuffers_.insert({id, ShaderBuffer{buffer, true, size, bindLocation, GL_SHADER_STORAGE_BUFFER}});
    return id;
}

void OpenGLApi::UpdateShaderBuffer(uint32 id, void const* buffer)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        const auto& b = iter->second;
        glBindBuffer(GL_UNIFORM_BUFFER, b.glId);
        glBufferSubData(GL_UNIFORM_BUFFER, 0, b.bufferSize, buffer);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }
}

void OpenGLApi::UpdateShaderStorageBuffer(uint32 id, const void* data, uint32 newSize)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        auto& bufferInfo = iter->second;
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, bufferInfo.glId);

        if (newSize > bufferInfo.bufferSize)
        {
            glBufferData(GL_SHADER_STORAGE_BUFFER, newSize, data, GL_DYNAMIC_DRAW);
            bufferInfo.bufferSize = newSize;
        }
        else
        {
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, newSize, data);
        }
    }
}
void* OpenGLApi::MapShaderStorageBuffer(uint32 id, uint32 bufferSize, uint32 flags)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        const auto& bufferInfo = iter->second;
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, bufferInfo.glId);

        GLbitfield glFlags = 0;
        if (flags & GraphicsApi::WRITE)
            glFlags |= GL_MAP_WRITE_BIT;
        if (flags & GraphicsApi::READ)
            glFlags |= GL_MAP_READ_BIT;
        if (flags & GraphicsApi::INVALIDATE)
            glFlags |= GL_MAP_INVALIDATE_BUFFER_BIT;
        if (flags & GraphicsApi::PERSISTENT)
            glFlags |= GL_MAP_PERSISTENT_BIT;
        if (flags & GraphicsApi::COHERENT)
            glFlags |= GL_MAP_COHERENT_BIT;

        void* ptr = glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, bufferSize, glFlags);

        return ptr;
    }
    return nullptr;
}
void OpenGLApi::UnmapShaderStorageBuffer(uint32 id)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        const auto& bufferInfo = iter->second;
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, bufferInfo.glId);
        glUnmapBuffer(GL_SHADER_STORAGE_BUFFER);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    }
}

uint32 OpenGLApi::BindShaderBuffer(uint32 id)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        const auto& b = iter->second;
        uint32 result = bindedShaderBuffers_[b.bindLocation];

        bindedShaderBuffers_[b.bindLocation] = id;
        glBindBufferBase(b.type, b.bindLocation, b.glId);

        return result;
    }
    return std::numeric_limits<uint32>::max();
}

void CreateGlTexture(GLuint texture, GraphicsApi::TextureType type, GraphicsApi::TextureFilter filter,
                     GraphicsApi::TextureMipmap mimpamp, const vec2ui& size, const void* data, const std::optional<size_t>& pitch,
                     uint8 channels)
{
    auto params = GetTextureTypeParams(type);

    glBindTexture(params.target, texture);

    if (pitch and *pitch > 0)
    {
        glPixelStorei(GL_UNPACK_ROW_LENGTH, static_cast<GLint>(*pitch / channels));
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    }
    else
    {
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }

    // GLsizei levels = 1;
    // if (mimpamp == GraphicsApi::TextureMipmap::LINEAR)
    // {
    //     levels = static_cast<GLsizei>(std::floor(std::log2(std::max(size.x, size.y)))) + 1;
    // }
    //  glTexStorage2D(params.target, levels, params.internalFormat, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));

    glTexImage2D(params.target, 0, params.internalFormat, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), 0,
                 params.format, params.dataType, data);

    if (data != nullptr)
    {
        glTexSubImage2D(params.target, 0, 0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y), params.format,
                        params.dataType, data);
    }

    glTexParameteri(params.target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(params.target, GL_TEXTURE_WRAP_T, GL_REPEAT);

    if (mimpamp == GraphicsApi::TextureMipmap::LINEAR)
    {
        glGenerateMipmap(params.target);
        glTexParameteri(params.target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameterf(params.target, GL_TEXTURE_LOD_BIAS, 0);
    }
    else
    {
        glTexParameterf(params.target, GL_TEXTURE_MIN_FILTER, textureFilterMap_.at(filter));
        glTexParameterf(params.target, GL_TEXTURE_MAG_FILTER, textureFilterMap_.at(filter));
    }

    glBindTexture(params.target, 0);
}

GraphicsApi::ID OpenGLApi::CreateTexture(const Utils::Image& image, GraphicsApi::TextureFilter filter,
                                         GraphicsApi::TextureMipmap mipmap)
{
    GLuint texture;
    glGenTextures(1, &texture);

    auto errorString = GetGlError();
    if (not errorString.empty())
    {
        LOG_DEBUG << errorString;
        return {};
    }
    GraphicsApi::TextureType type{GraphicsApi::TextureType::U8_RGBA};
    uint32 dataTypeSize = 0;
    auto channels       = image.getChannelsCount();
    std::visit(
        visitor{
            [&](const std::vector<uint8>&)
            {
                switch (channels)
                {
                    case 4:
                        type         = GraphicsApi::TextureType::U8_RGBA;
                        dataTypeSize = sizeof(uint8) * 4;
                        break;
                    default:
                        LOG_ERROR << "Not implemented.";
                }
            },
            [&](const std::vector<uint16>& data)
            {
                switch (channels)
                {
                    case 1:
                        type         = GraphicsApi::TextureType::U16_RED;  // lub odpowiednik w Twoim enumie dla 16-bit
                        dataTypeSize = sizeof(uint16);                     // 2 bajty na jeden kanał
                        break;
                    case 2:
                        type         = GraphicsApi::TextureType::U16_RG;
                        dataTypeSize = sizeof(uint16) * 2;
                        break;
                    case 4:
                        type         = GraphicsApi::TextureType::U16_RGBA;
                        dataTypeSize = sizeof(uint16) * 4;
                        break;
                    default:
                        LOG_ERROR << "Not implemented channels for uint16 texture.";
                }
            },
            [&](const std::vector<float>&)
            {
                switch (channels)
                {
                    case 1:
                        type         = GraphicsApi::TextureType::FLOAT_TEXTURE_1D;
                        dataTypeSize = sizeof(float);
                        break;
                    case 2:
                        type         = GraphicsApi::TextureType::FLOAT_TEXTURE_2D;
                        dataTypeSize = sizeof(float) * 2;
                        break;
                    case 3:
                        type         = GraphicsApi::TextureType::FLOAT_TEXTURE_3D;
                        dataTypeSize = sizeof(float) * 3;
                        break;
                    case 4:
                        type         = GraphicsApi::TextureType::FLOAT_TEXTURE_4D;
                        dataTypeSize = sizeof(float) * 4;
                        break;
                    default:
                        LOG_ERROR << "Not implemented.";
                }
            },
            [](std::monostate) { LOG_ERROR << "Image data not set!"; },
        },
        image.getImageData());

    CreateGlTexture(texture, type, filter, mipmap, image.size(), image.getRawDataPtr(), image.pitch, channels);

    int64 bytes = image.size().x * image.size().y * dataTypeSize;
    allocatedBytes(bytes);

    auto rid = impl_->idPool_.ToUint(texture);
    createdObjectIds.insert({rid, ObjectType::TEXTURE_2D});
    allocatedTextureBytes.insert({rid, bytes});

    GraphicsApi::TextureInfo texutreInfo;
    texutreInfo.id            = rid;
    texutreInfo.size          = vec3(image.size(), channels);
    texutreInfo.textureFilter = filter;
    texutreInfo.textureMipmap = mipmap;
    texutreInfo.textureType   = type;

    impl_->textureInfos_.insert({rid, texutreInfo});

    return rid;
}

GraphicsApi::ID OpenGLApi::CreateTexture(const std::vector<Utils::Image>& images, GraphicsApi::TextureFilter filter,
                                         GraphicsApi::TextureMipmap mipmap)
{
    if (images.empty())
        return {};

    GLuint texture;
    glGenTextures(1, &texture);

    const auto& firstImg = images[0];
    auto size            = firstImg.size();
    auto channels        = firstImg.getChannelsCount();
    int layers           = static_cast<int>(images.size());

    GraphicsApi::TextureType type{GraphicsApi::TextureType::U8_RGBA};
    GLenum glInternalFormat = GL_RGBA8;
    GLenum glFormat         = GL_RGBA;
    GLenum glDataType       = GL_UNSIGNED_BYTE;
    uint32 pixelSize        = 0;

    std::visit(visitor{[&](const std::vector<uint8>&)
                       {
                           if (channels == 4)
                           {
                               type             = GraphicsApi::TextureType::U8_RGBA;
                               glInternalFormat = GL_RGBA8;
                               glFormat         = GL_RGBA;
                               glDataType       = GL_UNSIGNED_BYTE;
                               pixelSize        = sizeof(uint8) * 4;
                           }
                           else if (channels == 1)
                           {
                               type             = GraphicsApi::TextureType::U8_RED;
                               glInternalFormat = GL_R8;
                               glFormat         = GL_RED;
                               glDataType       = GL_UNSIGNED_BYTE;
                               pixelSize        = sizeof(uint8) * 1;
                           }
                       },
                       [&](const std::vector<uint16>&)
                       {
                           glDataType = GL_UNSIGNED_SHORT;
                           switch (channels)
                           {
                               case 1:
                                   type             = GraphicsApi::TextureType::U16_RED;
                                   glInternalFormat = GL_R16;
                                   glFormat         = GL_RED;
                                   pixelSize        = sizeof(uint16) * 1;
                                   break;
                               case 2:
                                   type             = GraphicsApi::TextureType::U16_RG;
                                   glInternalFormat = GL_RG16;
                                   glFormat         = GL_RG;
                                   pixelSize        = sizeof(uint16) * 2;
                                   break;
                               case 4:
                                   type             = GraphicsApi::TextureType::U16_RGBA;
                                   glInternalFormat = GL_RGBA16;
                                   glFormat         = GL_RGBA;
                                   pixelSize        = sizeof(uint16) * 4;
                                   break;
                               default:
                                   LOG_ERROR << "Unsupported number of channels for uint16 texture: " << channels;
                                   break;
                           }
                       },
                       [&](const std::vector<float>&)
                       {
                           glDataType = GL_FLOAT;
                           switch (channels)
                           {
                               case 1:
                                   type             = GraphicsApi::TextureType::FLOAT_TEXTURE_1D;
                                   glInternalFormat = GL_R32F;
                                   glFormat         = GL_RED;
                                   pixelSize        = sizeof(float) * 1;
                                   break;
                               case 2:
                                   type             = GraphicsApi::TextureType::FLOAT_TEXTURE_2D;
                                   glInternalFormat = GL_RG32F;
                                   glFormat         = GL_RG;
                                   pixelSize        = sizeof(float) * 2;
                                   break;
                               case 3:
                                   type             = GraphicsApi::TextureType::FLOAT_TEXTURE_3D;
                                   glInternalFormat = GL_RGB32F;
                                   glFormat         = GL_RGB;
                                   pixelSize        = sizeof(float) * 3;
                                   break;
                               case 4:
                                   type             = GraphicsApi::TextureType::FLOAT_TEXTURE_4D;
                                   glInternalFormat = GL_RGBA32F;
                                   glFormat         = GL_RGBA;
                                   pixelSize        = sizeof(float) * 4;
                                   break;
                               default:
                                   LOG_ERROR << "Unsupported number of channels for float texture: " << channels;
                                   break;
                           }
                       },
                       [](std::monostate) { LOG_ERROR << "Image data not set!"; }},
               firstImg.getImageData());

    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);

    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, glInternalFormat, size.x, size.y, layers, 0, glFormat, glDataType, nullptr);

    for (int i = 0; i < layers; ++i)
    {
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, size.x, size.y, 1, glFormat, glDataType, images[i].getRawDataPtr());
    }

    ApplyTextureParameters(GL_TEXTURE_2D_ARRAY, filter, mipmap);

    if (mipmap == GraphicsApi::TextureMipmap::LINEAR)
    {
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }

    // Statystyki i zarządzanie zasobami
    int64 totalBytes = static_cast<int64>(size.x) * size.y * layers * pixelSize;
    allocatedBytes(totalBytes);

    auto rid = impl_->idPool_.ToUint(texture);
    createdObjectIds.insert({rid, ObjectType::TEXTURE_2D_ARRAY});
    allocatedTextureBytes.insert({rid, totalBytes});

    // Info o teksturze
    GraphicsApi::TextureInfo texInfo;
    texInfo.id            = rid;
    texInfo.layers        = layers;
    texInfo.size          = vec3ui(size, channels);
    texInfo.textureFilter = filter;
    texInfo.textureMipmap = mipmap;
    texInfo.textureType   = type;

    impl_->textureInfos_.insert({rid, texInfo});

    LOG_DEBUG << "Array texture created rid: " << rid << ", glId : " << texture;

    return rid;
}

GraphicsApi::ID OpenGLApi::CreateTextureStorage(GraphicsApi::TextureType, GraphicsApi::TextureFilter filter, int32 N)
{
    GLuint texture;
    glGenTextures(1, &texture);

    auto errorString = GetGlError();
    if (not errorString.empty())
    {
        LOG_ERROR << errorString;
        return {};
    }

    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, static_cast<GLsizei>(log(N) / log(2)), GL_RGBA32F, N, N);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, textureFilterMap_[filter]);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, textureFilterMap_[filter]);

    auto rid = impl_->idPool_.ToUint(texture);
    createdObjectIds.insert({rid, ObjectType::TEXTURE_2D});

    GraphicsApi::TextureInfo texutreInfo;
    texutreInfo.id            = rid;
    texutreInfo.size          = vec3ui(static_cast<uint32>(N), static_cast<uint32>(N), 4);
    texutreInfo.textureFilter = filter;
    texutreInfo.textureMipmap = GraphicsApi::TextureMipmap::NONE;
    texutreInfo.textureType   = GraphicsApi::TextureType::FLOAT_TEXTURE_4D;
    impl_->textureInfos_.insert({rid, texutreInfo});

    return rid;
}

void OpenGLApi::ApplyTextureParameters(GLenum target, GraphicsApi::TextureFilter filter, GraphicsApi::TextureMipmap mipmap)
{
    GLint glFilter = static_cast<GLint>(textureFilterMap_.at(filter));

    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, glFilter);

    if (mipmap == GraphicsApi::TextureMipmap::LINEAR)
    {
        glGenerateMipmap(target);
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameterf(target, GL_TEXTURE_LOD_BIAS, 0.0f);
    }
    else
    {
        glTexParameteri(target, GL_TEXTURE_MIN_FILTER, glFilter);
    }

    glTexParameteri(target, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(target, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

GraphicsApi::ID OpenGLApi::CreateCubMapTexture(const std::array<Utils::Image, 6>& images)
{
    uint32 id;
    glGenTextures(1, &id);
    GLenum hubo_error = glGetError();

    if (hubo_error)
    {
        return {};
    }

    glBindTexture(GL_TEXTURE_CUBE_MAP, id);
    int i = 0;
    int64 bytes{0};

    for (const auto& image : images)
    {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + static_cast<GLenum>(i++), 0, GL_RGBA, static_cast<GLsizei>(image.width),
                     static_cast<GLsizei>(image.height), 0, GL_RGBA, GL_UNSIGNED_BYTE, image.getRawDataPtr());
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        bytes += image.width * image.height * 4;
    }
    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
    allocatedBytes(bytes);

    auto rid              = impl_->idPool_.ToUint(id);
    createdObjectIds[rid] = ObjectType::TEXTURE_CUBE_MAP;
    allocatedTextureBytes.insert({rid, bytes});
    return rid;
}

void OpenGLApi::GenerateMipmaps(IdType textureId)
{
    auto objectIter = createdObjectIds.find(textureId);
    if (objectIter == createdObjectIds.end())
    {
        LOG_ERROR << "Texture not found in objects.";
        return;
    }

    GLuint tex    = impl_->idPool_.ToGL(textureId);
    GLenum target = (objectIter->second == ObjectType::TEXTURE_2D_ARRAY) ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;

    glBindTexture(target, tex);
    glGenerateMipmap(target);

    glBindTexture(target, 0);

    LOG_DEBUG << "Mipmaps generated for texture ID: " << tex;
}

void OpenGLApi::UpdateTexture(uint32 id, const vec2ui& offset, const Utils::Image& image)
{
    if (image.empty())
    {
        LOG_ERROR << "Update image without data";
        return;
    }
    auto iter = impl_->textureInfos_.find(id);
    if (iter == impl_->textureInfos_.end())
    {
        return;
    }

    auto& textureInfo = iter->second;
    auto params       = GetTextureTypeParams(textureInfo.textureType);

    BindTexture(id);
    glTexSubImage2D(params.target, 0, static_cast<GLint>(offset.x), static_cast<GLint>(offset.y),
                    static_cast<GLsizei>(image.width), static_cast<GLsizei>(image.height), params.format, params.dataType,
                    image.getRawDataPtr());
}
void OpenGLApi::UpdateTexture(uint32 id, const Utils::Image& image)
{
    auto iter = impl_->textureInfos_.find(id);
    if (iter == impl_->textureInfos_.end())
    {
        LOG_ERROR << "Texture not found id : " << id;
        return;
    }

    auto& textureInfo = iter->second;
    auto glId         = impl_->idPool_.ToGL(id);

    CreateGlTexture(glId, textureInfo.textureType, textureInfo.textureFilter, textureInfo.textureMipmap, image.size(),
                    image.getRawDataPtr(), image.pitch, image.channels_);
    textureInfo.size = vec3ui(image.size(), image.getChannelsCount());
}

void OpenGLApi::ClearTexture(uint32 id, const Color& color)
{
    glClearTexImage(impl_->idPool_.ToGL(id), 0, GL_RGBA, GL_FLOAT, &color.value);
}

void OpenGLApi::EnableBlend()
{
    glEnable(GL_BLEND);
}

void OpenGLApi::DisableBlend()
{
    glDisable(GL_BLEND);
}

void OpenGLApi::EnableDepthMask()
{
    glDepthMask(GL_TRUE);
}

void OpenGLApi::DisableDepthMask()
{
    glDepthMask(GL_FALSE);
}

void OpenGLApi::ActiveTexture(uint32 nr)
{
    ActiveTexture(nr, 0);
}

void OpenGLApi::ActiveTexture(uint32 nr, uint32 id)
{
    auto openGLId = impl_->idPool_.ToGL(id);
    glActiveTexture(GL_TEXTURE0 + nr);

    auto iter = createdObjectIds.find(id);

    if (iter != createdObjectIds.end())
    {
        switch (iter->second)
        {
            case ObjectType::TEXTURE_CUBE_MAP:
                glBindTexture(GL_TEXTURE_CUBE_MAP, openGLId);
                break;
            case ObjectType::TEXTURE_2D_ARRAY:
                glBindTexture(GL_TEXTURE_2D_ARRAY, openGLId);
                break;
            case ObjectType::TEXTURE_2D:
            default:
                glBindTexture(GL_TEXTURE_2D, openGLId);
                break;
        }
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, openGLId);
    }
}

void OpenGLApi::DeleteObject(uint32 id)
{
    if (id == 0)
    {
        return;
    }

    auto iter = createdObjectIds.find(id);
    if (iter == createdObjectIds.end())
    {
        LOG_DEBUG << "Object not found " << id;
        return;
    }

    auto openGLId = impl_->idPool_.ToGL(id);

    switch (iter->second)
    {
        case ObjectType::SHADER_PROGRAM:
            DeleteShader(id);
            break;
        case ObjectType::TEXTURE_2D:
        {
            glDeleteTextures(1, &openGLId);
            auto iter = allocatedTextureBytes.find(id);
            if (iter != allocatedTextureBytes.end())
                allocatedBytes(-1 * iter->second);
            break;
        }
        case ObjectType::TEXTURE_CUBE_MAP:
        {
            glDeleteTextures(1, &openGLId);

            auto iter = allocatedTextureBytes.find(id);
            if (iter != allocatedTextureBytes.end())
                allocatedBytes(-1 * iter->second);
            break;
        }
        case ObjectType::RENDER_BUFFER:
            glDeleteRenderbuffers(1, &openGLId);
            break;
            // case ObjectType::FRAME_BUFFER:
            // DeleteFrameBuffer(id);
            break;
        case ObjectType::MESH:
            DeleteMesh(id);
            break;

        default:
            break;
    }

    // LOG_DEBUG << "Delete object :" << id << ", type :  " << magic_enum::enum_name(iter->second);
    createdObjectIds.erase(id);
}

void OpenGLApi::DeleteObject(const std::vector<uint32>& ids)
{
    std::vector<uint32> meshesToDelete;
    std::vector<uint32> texturesToDelete;

    for (auto id : ids)
    {
        if (id == 0)
        {
            return;
        }
        auto iter = createdObjectIds.find(id);
        if (iter == createdObjectIds.end())
        {
            LOG_DEBUG << "Object not found " << id;
            return;
        }

        auto openGLId = impl_->idPool_.ToGL(id);

        switch (iter->second)
        {
            case ObjectType::SHADER_PROGRAM:
                DeleteShader(id);
                break;
            case ObjectType::TEXTURE_2D:
            {
                texturesToDelete.push_back(openGLId);
                auto iter = allocatedTextureBytes.find(id);
                if (iter != allocatedTextureBytes.end())
                    allocatedBytes(-1 * iter->second);
                break;
            }
            case ObjectType::TEXTURE_CUBE_MAP:
            {
                texturesToDelete.push_back(openGLId);
                auto iter = allocatedTextureBytes.find(id);
                if (iter != allocatedTextureBytes.end())
                    allocatedBytes(-1 * iter->second);
                break;
            }
            case ObjectType::RENDER_BUFFER:
                glDeleteRenderbuffers(1, &openGLId);
                break;

            case ObjectType::MESH:
                meshesToDelete.push_back(id);
                break;

            default:
                break;
        }

        createdObjectIds.erase(id);
    }

    if (not meshesToDelete.empty())
    {
        DeleteMesh(meshesToDelete);
    }

    if (not texturesToDelete.empty())
    {
        glDeleteTextures(static_cast<GLsizei>(texturesToDelete.size()), texturesToDelete.data());
    }
}

void OpenGLApi::DeleteShaderBuffer(uint32 id)
{
    const auto& iter = impl_->shaderBuffers_.find(id);

    if (iter != impl_->shaderBuffers_.end())
    {
        const auto& bufferInfo = iter->second;
        glDeleteBuffers(1, &bufferInfo.glId);
        impl_->shaderBufferIdPool_.releaseId(id);
        impl_->shaderBuffers_.erase(iter);
    }
    else
    {
        LOG_WARN << "Shader buffer not found id = " << id;
    }
}

void OpenGLApi::DeleteShaderBuffer(const std::vector<uint32>& ids)
{
    std::vector<uint32> toRelease;
    toRelease.reserve(ids.size());

    for (auto id : ids)
    {
        const auto& iter = impl_->shaderBuffers_.find(id);
        if (iter != impl_->shaderBuffers_.end())
        {
            const auto& bufferInfo = iter->second;
            toRelease.push_back(bufferInfo.glId);

            impl_->shaderBufferIdPool_.releaseId(id);
            impl_->shaderBuffers_.erase(iter);
        }
        else
        {
            LOG_WARN << "Shader buffer not found id = " << id;
        }
    }

    if (not toRelease.empty())
    {
        glDeleteBuffers(static_cast<GLsizei>(toRelease.size()), toRelease.data());
    }
}

std::string OpenGLApi::GetBufferStatus()
{
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

    if (status != GL_FRAMEBUFFER_COMPLETE)
    {
        LOG_ERROR << "FB error, status: " << status;
        return std::to_string(status);
    }

    return std::string();
}

GraphicsApi::ID OpenGLApi::CreatePatchMesh(const std::vector<float>& patches)
{
    if (not impl_->maxPatchVertices_)
    {
        return {};
    }

    auto rid = impl_->idPool_.ToUint(0);
    createdObjectIds.insert({rid, ObjectType::MESH});
    openGlMeshes_.insert({rid, {}});

    auto& mesh = openGlMeshes_.at(rid);
    VaoCreator vaoCreator;
    vaoCreator.AddStaticAttributePatch(VertexBufferObjects::POSITION, 2, patches);
    mesh             = Convert(vaoCreator.Get());
    mesh.renderType  = GraphicsApi::RenderType::PATCHES;
    mesh.vertexCount = static_cast<GLsizei>(patches.size());
    return rid;
}

GraphicsApi::ID OpenGLApi::CreatePurePatchMeshInstanced(uint32 patch, uint32 count)
{
    if (not impl_->maxPatchVertices_)
    {
        return {};
    }

    uint32 vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glPatchParameteri(GL_PATCH_VERTICES, patch);

    auto rid = impl_->idPool_.ToUint(vao);
    createdObjectIds.insert({rid, ObjectType::MESH});
    openGlMeshes_.insert({rid, {}});
    openGlMeshes_.at(rid).instancesCount = count;
    openGlMeshes_.at(rid).patches        = patch;
    openGlMeshes_.at(rid).renderType     = GraphicsApi::RenderType::PATCHES;
    return rid;
}

GraphicsApi::ID OpenGLApi::CreateMesh(const GraphicsApi::MeshRawData& meshRawData, GraphicsApi::RenderType type)
{
    auto rid = impl_->idPool_.ToUint(0);
    createdObjectIds.insert({rid, ObjectType::MESH});

    openGlMeshes_.insert({rid, {}});
    auto& mesh = openGlMeshes_.at(rid);

    CreateDebugNormalMesh(rid, meshRawData);

    VaoCreator vaoCreator;
    vaoCreator.AddIndicesBuffer(meshRawData.indices_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::POSITION, 3, meshRawData.positions_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::TEXT_COORD, 2, meshRawData.textCoords_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::NORMAL, 3, meshRawData.normals_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::TANGENT, 3, meshRawData.tangents_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::WEIGHTS, GraphicsApi::MAX_BONES_PER_VERTEX, meshRawData.bonesWeights_);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::JOINTS, GraphicsApi::MAX_BONES_PER_VERTEX, meshRawData.joinIds_);
    mesh            = Convert(vaoCreator.Get());
    mesh.renderType = type;

    allocatedBytes(vaoCreator.Get().sizeInBytes);
    return rid;
}

GraphicsApi::ID OpenGLApi::CreateDynamicLineMesh()
{
    auto rid = impl_->idPool_.ToUint(0);
    createdObjectIds.insert({rid, ObjectType::MESH});

    openGlMeshes_.insert({rid, {}});
    auto& mesh = openGlMeshes_.at(rid);

    VaoCreator vaoCreator;
    vaoCreator.SetSize(0);
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::POSITION, 3);
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::NORMAL, 3);

    allocatedBytes(vaoCreator.Get().sizeInBytes);

    mesh            = Convert(vaoCreator.Get());
    mesh.renderType = GraphicsApi::RenderType::LINES;
    return rid;
}

GraphicsApi::ID OpenGLApi::CreateParticle()
{
    auto rid = impl_->idPool_.ToUint(0);
    createdObjectIds.insert({rid, ObjectType::MESH});

    openGlMeshes_.insert({rid, {}});
    auto& mesh = openGlMeshes_.at(rid);

    FloatAttributeVec vertex      = {-1, 1, 0, -1, -1, 0, 1, -1, 0, 1, 1, 0};
    FloatAttributeVec text_coords = {0, 0, 0, 1, 1, 1, 1, 0};
    IndicesVector indices         = {0, 1, 3, 3, 1, 2};

    VaoCreator vaoCreator;
    vaoCreator.AddIndicesBuffer(indices);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::POSITION, 3, vertex);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::TEXT_COORD, 2, text_coords);
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::TRANSFORM_MATRIX, 4, sizeof(mat4));
    mesh = Convert(vaoCreator.Get());
    allocatedBytes(vaoCreator.Get().sizeInBytes);
    return rid;
}
GraphicsApi::ID OpenGLApi::CreateAnimatedParticle()
{
    auto rid = impl_->idPool_.ToUint(0);
    createdObjectIds.insert({rid, ObjectType::MESH});

    openGlMeshes_.insert({rid, {}});
    auto& mesh = openGlMeshes_.at(rid);

    FloatAttributeVec vertex      = {-1, 1, 0, -1, -1, 0, 1, -1, 0, 1, 1, 0};
    FloatAttributeVec text_coords = {0, 0, 0, 1, 1, 1, 1, 0};
    IndicesVector indices         = {0, 1, 3, 3, 1, 2};

    VaoCreator vaoCreator;
    vaoCreator.AddIndicesBuffer(indices);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::POSITION, 3, vertex);
    vaoCreator.AddStaticAttribute(VertexBufferObjects::TEXT_COORD, 2, text_coords);
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::TRANSFORM_MATRIX, 4, sizeof(mat4));
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::TEXTURE_OFFSET, 4, sizeof(vec4));
    vaoCreator.AllocateDynamicAttribute(VertexBufferObjects::BLEND_FACTOR, 1, sizeof(float));
    mesh = Convert(vaoCreator.Get());

    allocatedBytes(vaoCreator.Get().sizeInBytes);
    return rid;
}
void OpenGLApi::Compute(uint32 x, uint32 y, uint32 z)
{
    glDispatchCompute(x, y, z);
    glFinish();
}
struct FloatBufferMatrix
{
    std::vector<float> rows[4];
};

void pushRow(const mat4& matrix, int row, std::vector<float>& dest)
{
    dest.push_back(matrix[row][0]);
    dest.push_back(matrix[row][1]);
    dest.push_back(matrix[row][2]);
    dest.push_back(matrix[row][3]);
}

FloatBufferMatrix GetFloatBufferMatrix(const std::vector<mat4>& matrixes)
{
    FloatBufferMatrix result;
    result.rows[0].reserve(matrixes.size() * 4);
    result.rows[1].reserve(matrixes.size() * 4);
    result.rows[2].reserve(matrixes.size() * 4);
    result.rows[3].reserve(matrixes.size() * 4);
    for (const auto& mat : matrixes)
    {
        for (uint8 i = 0; i < 4; ++i)
        {
            pushRow(mat, i, result.rows[i]);
        }
    }
    return result;
}

void OpenGLApi::UpdateMatrixes(uint32 objectId, const std::vector<mat4>& mat)
{
    auto iter = openGlMeshes_.find(objectId);
    if (iter == openGlMeshes_.end())
        return;
    auto& obj = iter->second;

    glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::TRANSFORM_MATRIX]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(mat4) * mat.size(), &mat[0], GL_STREAM_DRAW);
}

void UpdateVBO(OpenGLMesh& obj, VertexBufferObjects type, const std::vector<float>& data)
{
    glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[type]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * data.size(), &data[0], GL_STREAM_DRAW);
}

void OpenGLApi::UpdateMesh(uint32 objectId, const GraphicsApi::MeshRawData& data, const std::set<VertexBufferObjects>& buffers)
{
    auto iter = openGlMeshes_.find(objectId);
    if (iter == openGlMeshes_.end())
        return;
    auto& obj = iter->second;

    for (auto& buffer : buffers)
    {
        switch (buffer)
        {
            case VertexBufferObjects::POSITION:
                if (not obj.useIndiecies)
                {
                    obj.vertexCount = static_cast<GLsizei>(data.positions_.size() / 3);
                }
                UpdateVBO(obj, buffer, data.positions_);
                break;
            case VertexBufferObjects::TEXT_COORD:
                UpdateVBO(obj, buffer, data.textCoords_);
                break;
            case VertexBufferObjects::NORMAL:
                UpdateVBO(obj, buffer, data.normals_);
                break;
            case VertexBufferObjects::TANGENT:
                UpdateVBO(obj, buffer, data.tangents_);
                break;
            default:
                LOG_ERROR << "Update not implemented.";
        }
    }

    CreateDebugNormalMesh(objectId, data);
}
void OpenGLApi::UpdateLineMesh(uint32 objectId, const GraphicsApi::LineMesh& mesh)
{
    auto iter = openGlMeshes_.find(objectId);
    if (iter == openGlMeshes_.end())
        return;

    auto& obj       = iter->second;
    obj.vertexCount = static_cast<GLsizei>(mesh.positions_.size());

    glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::POSITION]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * mesh.positions_.size(), &mesh.positions_[0], GL_STREAM_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, obj.vbos[VertexBufferObjects::NORMAL]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * mesh.colors_.size(), &mesh.colors_[0], GL_STREAM_DRAW);
}
void OpenGLApi::UpdateOffset(uint32 objectId, const std::vector<vec4>& offset)
{
    auto iter = openGlMeshes_.find(objectId);
    if (iter == openGlMeshes_.end())
        return;
    auto& mesh = iter->second;

    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbos[VertexBufferObjects::TEXTURE_OFFSET]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vec4) * offset.size(), &offset[0], GL_STREAM_DRAW);
}
void OpenGLApi::UpdateBlend(uint32 objectId, const std::vector<float>& blendFactor)
{
    auto iter = openGlMeshes_.find(objectId);
    if (iter == openGlMeshes_.end())
        return;
    auto& mesh = iter->second;

    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbos[VertexBufferObjects::BLEND_FACTOR]);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * blendFactor.size(), &blendFactor[0], GL_STREAM_DRAW);
}
void OpenGLApi::RenderPurePatchedMeshInstances(uint32 id)
{
    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;
    auto& mesh = iter->second;

    glBindVertexArray(mesh.vao);
    glDrawArraysInstanced(GL_PATCHES, 0, mesh.patches, mesh.instancesCount);
}

void OpenGLApi::RenderMesh(uint32 id)
{
    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;

    auto& mesh = iter->second;

    glBindVertexArray(mesh.vao);

    if (mesh.useIndiecies)
    {
        glDrawElements(renderTypeMap_.at(mesh.renderType), mesh.vertexCount, GL_UNSIGNED_INT, nullptr);
    }
    else
    {
        glDrawArrays(renderTypeMap_.at(mesh.renderType), 0, mesh.vertexCount);
    }
}

void OpenGLApi::RenderProcedural(uint32 count)
{
    if (count > 0)
    {
        static GLuint dummyVao = 0;
        if (dummyVao == 0)
        {
            glGenVertexArrays(1, &dummyVao);
        }

        glBindVertexArray(dummyVao);
        glDrawArrays(GL_TRIANGLES, 0, count);

        GLenum err;
        while ((err = glGetError()) != GL_NO_ERROR)
        {
            LOG_ERROR << "RenderProcedural error: " << err;
        }
    }
    else
    {
        LOG_WARN << "Count is 0";
    }

    // GLuint64 handle = glGetTextureHandleARB(0);
    // glMakeTextureHandleResidentARB(handle);
}

void OpenGLApi::RenderTriangleStripMesh(uint32 id)
{
    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;

    auto& mesh = iter->second;

    glBindVertexArray(mesh.vao);
    glDrawElements(GL_TRIANGLE_STRIP, mesh.vertexCount, GL_UNSIGNED_INT, nullptr);
}

void OpenGLApi::RenderMeshInstanced(uint32 id, uint32 istanced)
{
    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;

    auto& mesh = iter->second;
    glBindVertexArray(mesh.vao);

    if (mesh.useIndiecies)
    {
        glDrawElementsInstanced(renderTypeMap_.at(mesh.renderType), mesh.vertexCount, GL_UNSIGNED_INT, nullptr, istanced);
    }
    else
    {
        glDrawArraysInstanced(renderTypeMap_.at(mesh.renderType), 0, mesh.vertexCount, istanced);
    }
}

void OpenGLApi::RenderDebugNormals(uint32 referentMeshId)
{
    auto meshIdIter = impl_->debugNormalsMesh_.find(referentMeshId);
    if (meshIdIter != impl_->debugNormalsMesh_.end())
    {
        if (meshIdIter->second.id_)
        {
            RenderMesh(*meshIdIter->second.id_);
        }
    }
}

void OpenGLApi::RenderPoints(uint32 id)
{
    auto iter = openGlMeshes_.find(id);
    if (iter == openGlMeshes_.end())
        return;
    auto& mesh = iter->second;
    glBindVertexArray(mesh.vao);
    glDrawArrays(GL_POINTS, 0, mesh.vertexCount);
}

void OpenGLApi::RenderQuad()
{
    quad_.Render(2);
}

void OpenGLApi::RenderQuadTs()
{
    quadTs_.Render(2);
}

void OpenGLApi::EnableClipingPlane(uint32 i)
{
    glEnable(GL_CLIP_DISTANCE0 + i);
}

void OpenGLApi::DisableCliping(uint32 i)
{
    glDisable(GL_CLIP_DISTANCE0 + i);
}

void OpenGLApi::EnableCulling()
{
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
}

void OpenGLApi::DisableCulling()
{
    glDisable(GL_CULL_FACE);
}

void OpenGLApi::SetViewPort(uint32 x, uint32 y, uint32 width, uint32 height)
{
    // LOG_DEBUG << "SetViewPort " << x << " " << y << " " << width << " " << height;
    glViewport(static_cast<GLint>(x), static_cast<GLint>(y), static_cast<GLint>(width), static_cast<GLint>(height));
}

void OpenGLApi::BindTexture(uint32 id) const
{
    auto& info    = impl_->textureInfos_[id];
    GLenum target = (info.layers > 1) ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;
    glBindTexture(target, impl_->idPool_.ToGL(id));
}

void OpenGLApi::BindImageTexture(uint32 id, GraphicsApi::TextureAccess acces)
{
    auto iter = textureAccessMap_.find(acces);
    if (iter != textureAccessMap_.end())
    {
        glActiveTexture(0);
        glBindImageTexture(0, impl_->idPool_.ToGL(id), 0, false, 0, iter->second, GL_RGBA32F);
    }
}

GraphicsApi::ID OpenGLApi::CreateShadowMap(uint32 sizex, uint32 sizey)
{
    auto glId = CreateDepthBufferAttachment(sizex, sizey);
    auto rid  = impl_->idPool_.ToUint(glId);
    createdObjectIds.insert({rid, ObjectType::TEXTURE_2D});

    allocatedBytes(sizex * sizey * sizeof(float));
    return rid;
}

void OpenGLApi::PolygonModeRender()
{
    if (polygonMode_)
        return;

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    polygonMode_ = true;
}

void OpenGLApi::LineModeRender()
{
    if (not polygonMode_)
        return;

    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    polygonMode_ = false;
}

void OpenGLApi::SetBlendFunction(GraphicsApi::BlendFunctionType type)
{
    glBlendEquation(GL_FUNC_ADD);
    switch (type)
    {
        case GraphicsApi::BlendFunctionType::ONE_MINUS_SRC_ALPHA:
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            break;
        case GraphicsApi::BlendFunctionType::ONE:
            glBlendFunc(GL_SRC_ALPHA, GL_ONE);
            break;
        case GraphicsApi::BlendFunctionType::ZERO:
            glBlendFunc(GL_SRC_ALPHA, GL_ZERO);
            break;
        case GraphicsApi::BlendFunctionType::SRC_COLOR:
            glBlendFunc(GL_SRC_ALPHA, GL_SRC_COLOR);
            break;
        case GraphicsApi::BlendFunctionType::ONE_MINUS_SRC_COLOR:
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_COLOR);
            break;
        case GraphicsApi::BlendFunctionType::DST_COLOR:
            glBlendFunc(GL_SRC_ALPHA, GL_DST_COLOR);
            break;
        case GraphicsApi::BlendFunctionType::SRC_ALPHA:
            glBlendFunc(GL_SRC_ALPHA, GL_SRC_ALPHA);
            break;
        case GraphicsApi::BlendFunctionType::ONE_MINUS_DST_COLOR:
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_DST_COLOR);
            break;
    }
}
void OpenGLApi::allocatedBytes(int64 bytes)
{
    allocatedBytes_ += bytes;
    // /* LOG TO FIX*/  LOG_ERROR << ("Textures + meshes, allocatedBytes = " + std::to_string(allocatedBytes_) + " (" +
    //         std::to_string(allocatedBytes_ / 1024 / 1024) + "MB)");
}
void OpenGLApi::CopyTexture(IdType src, IdType dst, uint32 width, uint32 height)
{
    auto srcIter = impl_->textureInfos_.find(src);
    if (srcIter == impl_->textureInfos_.end())
    {
        return;
    }
    auto dstIter = impl_->textureInfos_.find(dst);
    if (dstIter == impl_->textureInfos_.end())
    {
        return;
    }

    auto& srcTextureInfo = srcIter->second;
    auto& dstTextureInfo = dstIter->second;

    glCopyImageSubData(srcTextureInfo.id, GL_TEXTURE_2D, 0, 0, 0, 0, dstTextureInfo.id, GL_TEXTURE_2D, 0, 0, 0, 0, width, height,
                       1);
}

std::optional<Utils::Image> OpenGLApi::GetImage(IdType id) const
{
    auto iter = createdObjectIds.find(id);
    if (iter != createdObjectIds.end())
    {
        auto [objectId, type] = *iter;
        if (type == ObjectType::TEXTURE_2D)
        {
            if (impl_->textureInfos_.count(objectId) == 0)
            {
                LOG_DEBUG << "Texture info not found. Id : " << objectId;
            }
            const auto& textureInfo = GetTextureInfo(id);
            auto resultData         = GetTextureData(id);
            Utils::Image image;
            image.width  = textureInfo.size.x;
            image.height = textureInfo.size.y;
            image.setChannels(textureInfo.size.z);
            image.moveData(std::move(resultData));
            return image;
        }
        else if (type == ObjectType::TEXTURE_2D_ARRAY)
        {
            LOG_WARN << "To get array texture, use GetImageArray";
            return {};
        }
    }

    for (const auto& object : impl_->createdGraphicsObjects_)
    {
        switch (object.second)
        {
            case ObjectType::FRAME_BUFFER:
            {
                const auto& frameBuffer = impl_->frameBuffers_.at(object.first);
                auto maybeImage         = frameBuffer->GetImage(id);
                if (maybeImage)
                    return maybeImage;
            }
            break;
            default:
                LOG_ERROR << "not imeplmented";
                break;
        }
    }

    return std::nullopt;
}
std::vector<Utils::Image> OpenGLApi::GetImageArray(IdType id) const
{
    auto iter = createdObjectIds.find(id);
    if (iter != createdObjectIds.end())
    {
        auto [objectId, type] = *iter;

        if (type == ObjectType::TEXTURE_2D_ARRAY)
        {
            if (impl_->textureInfos_.count(iter->first) == 0)
            {
                return {};
            }

            const auto& textureInfo = GetTextureInfo(iter->first);
            auto resultData         = GetTextureData(iter->first);

            size_t layerSize = textureInfo.size.x * textureInfo.size.y * GetBytesPerPixel(textureInfo.textureType);
            size_t numLayers = textureInfo.layers;

            std::vector<Utils::Image> result;
            result.reserve(numLayers);

            for (size_t layer = 0; layer < numLayers; ++layer)
            {
                std::vector<uint8> layerData(resultData.begin() + (layer * layerSize),
                                             resultData.begin() + ((layer + 1) * layerSize));

                Utils::Image image;
                image.width  = textureInfo.size.x;
                image.height = textureInfo.size.y;
                image.setChannels(textureInfo.size.z);
                image.moveData(std::move(layerData));
                result.push_back(std::move(image));
            }
            return result;
        }
    }

    return {};
}
GraphicsApi::ClipSpaceOrigin OpenGLApi::GetClipSpaceOrigin() const
{
    return GraphicsApi::ClipSpaceOrigin::LowerLeft;
}
GraphicsApi::ClipSpaceDepth OpenGLApi::GetClipSpaceDepth() const
{
    return GraphicsApi::ClipSpaceDepth::NegativeOneToOne;
}

void OpenGLApi::DebugNormalMeshGeneration(bool v)
{
    debugNormalMeshGeneration = v;
}
std::optional<uint64_t> OpenGLApi::GetBindlessHandle(IdType id)
{
    auto openGLId = impl_->idPool_.ToGL(id);
    auto iter     = createdObjectIds.find(id);

    if (iter != createdObjectIds.end())
    {
        auto textureInfo = GetTextureInfo(iter->first);
        if (textureInfo)
        {
            if (textureInfo->bindlessHandle)
            {
                return textureInfo->bindlessHandle;
            }

            auto handle = glGetTextureHandleARB(openGLId);
            glMakeTextureHandleResidentARB(handle);
            textureInfo->bindlessHandle = handle;
        }
    }

    return std::nullopt;
}
}  // namespace OpenGLApi
