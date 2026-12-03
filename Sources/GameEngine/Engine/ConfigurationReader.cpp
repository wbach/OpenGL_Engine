#if defined(_WIN32) || defined(_WIN64)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef NTDDI_VERSION
#define NTDDI_VERSION 0x06010000
#endif
#endif

#include "ConfigurationReader.h"

#include <Logger/Log.h>
#include <sys/types.h>

#include <filesystem>
#include <iostream>

#include "Configuration.h"
#include "EngineDef.h"
#include "GameEngine/Engine/ConfigurationParams/ConfigurationEnumParam.h"
#include "GameEngine/Engine/ConfigurationParams/RendererParams/LightshaftsParams/LightshaftsParams.h"
#include "GameEngine/Engine/ConfigurationParams/RendererParams/SsaoParams/SsaoParams.h"

#ifdef USE_GNU
#include <pwd.h>
#include <unistd.h>
#endif

#if defined(_MSC_VER)
#include <Platform/Windows.hpp>
#endif

#include <Serialization/XML/XmlReader.h>
#include <Utils/Utils.h>

#include <Utils/FileSystem/FileSystemUtils.hpp>
#include <filesystem>
#include <iostream>
#include <magic_enum/magic_enum.hpp>
#include <string>

#include "Configuration.h"
#include "ConfigurationParams/ParamToString.h"
#include "ConfigurationWriter.h"
#include "EngineDef.h"
#include "GameEngine/Engine/ConfigurationParams/DebugParams/LineMeshVisualizatorParams.h"

#if defined(_WIN32) || defined(_WIN64)
#include <combaseapi.h>
#include <knownfolders.h>
#include <shlobj.h>
#include <windows.h>
#endif

namespace GameEngine
{
std::filesystem::path getGlobalConfigDirPath()
{
#if defined(_WIN32) || defined(_WIN64)
    PWSTR pszPath = NULL;
    HRESULT hr    = SHGetKnownFolderPath(FOLDERID_Documents, 0, NULL, &pszPath);
    if (SUCCEEDED(hr))
    {
        char str[1024];
        // Konwersja z formatu wchar_t* (pszPath) na char* (str)
        wcstombs(str, pszPath, 1023);

        // WAŻNE: Zwalniamy pamięć alokowaną przez system zanim wyjdziemy z funkcji
        CoTaskMemFree(pszPath);

        return std::filesystem::path(str) / "bengine";
    }
#elif defined(__EMSCRIPTEN__)
    return std::filesystem::path("/bengine");
#else
    struct passwd* pw = getpwuid(getuid());
    LOG_DEBUG << "Global config path: " << std::filesystem::path(pw->pw_dir) / ".config" / "bengine";
    if (pw and pw->pw_dir)
    {
        return std::filesystem::path(pw->pw_dir) / ".config" / "bengine";
    }
#endif
    LOG_WARN << "Global config path not found, using current directory.";
    return "";
}

std::filesystem::path getConfigFile()
{
    const std::string fileName = "UserConfig.xml";
    if (std::filesystem::exists(fileName))
        return fileName;

    for (const auto& entry : std::filesystem::directory_iterator("./"))
    {
        if (entry.is_regular_file())
        {
            std::string entryName = entry.path().filename().string();

            if (entryName.length() == fileName.length())
            {
                bool match = true;
                for (size_t i = 0; i < fileName.length(); ++i)
                {
                    if (std::tolower(entryName[i]) != std::tolower(fileName[i]))
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                {
                    return entry.path();
                }
            }
        }
    }

    return getGlobalConfigDirPath() / "UserConfig.xml";
}

void SetParamIfExist(Params::ConfigurationEnumParam<Params::Shadows::CascadeDistanceFunc>& param, const Attributes& attributes,
                     const std::string& paramName)
{
    auto attIter = attributes.find(paramName);

    if (attIter != attributes.end())
    {
        if (attIter->second == "linear")
        {
            param = Params::Shadows::CascadeDistanceFunc::linear;
        }
        else if (attIter->second == "quadratic")
        {
            param = Params::Shadows::CascadeDistanceFunc::quadratic;
        }
        else if (attIter->second == "exp")
        {
            param = Params::Shadows::CascadeDistanceFunc::exp;
        }
    }
}

void SetParamIfExist(bool& param, const Attributes& attributes, const std::string& paramName)
{
    if (attributes.count(paramName))
    {
        param = Utils::StringToBool(attributes.at(paramName));
    }
}
void SetParamIfExist(float& param, const Attributes& attributes, const std::string& paramName)
{
    if (attributes.count(paramName))
    {
        param = Utils::StringToFloat(attributes.at(paramName));
    }
}

void SetParamIfExist(uint32& param, const Attributes& attributes, const std::string& paramName)
{
    if (attributes.count(paramName))
    {
        param = Utils::StringToInt(attributes.at(paramName));
    }
}

void SetParamIfExist(std::string& param, const Attributes& attributes, const std::string& paramName)
{
    if (attributes.count(paramName))
    {
        param = attributes.at(paramName);
    }
}

void SetParam(bool& param, Attributes::const_iterator iter, const std::string& paramName)
{
    param = Utils::StringToBool(iter->second);
}

void SetParam(float& param, Attributes::const_iterator iter, const std::string& paramName)
{
    param = Utils::StringToFloat(iter->second);
}

void SetParam(uint32& param, const Attributes::const_iterator& iter, const std::string& paramName)
{
    param = Utils::StringToInt(iter->second);
}

void SetParam(std::string& param, Attributes::const_iterator iter, const std::string& paramName)
{
    param = iter->second;
}

template <class T>
void SetParamIfExist(Params::ConfigurationParam<T>& param, const Attributes& attributes, const std::string& paramName)
{
    const auto iter = attributes.find(paramName);
    if (iter != attributes.end())
    {
        T v;
        SetParam(v, iter, paramName);
        param.set(v);
    }
}

void SetParamIfExist(Params::ConfigurationParam<vec2ui>& param, const Attributes& attributes, const std::string& paramName1,
                     const std::string& paramName2)
{
    auto p1i = attributes.find(paramName1);
    auto p2i = attributes.find(paramName2);

    if (p1i != attributes.end() and p2i != attributes.end())
    {
        auto p1 = Utils::StringToInt(p1i->second);
        auto p2 = Utils::StringToInt(p2i->second);
        param.set(vec2ui(p1, p2));
    }
}

void Read(TreeNode& node, Params::Window& window)
{
    SetParamIfExist(window.name, node.attributes_, CSTR_WINDOW_NAME);
    SetParamIfExist(window.fullScreen, node.attributes_, CSTR_WINDOW_FULLSCREEN);
    SetParamIfExist(window.size, node.attributes_, CSTR_WINDOW_WIDTH, CSTR_WINDOW_HEIGHT);
}

void Read(TreeNode& node, Params::Sound& sound)
{
    SetParamIfExist(sound.isEnabled, node.attributes_, CSTR_SOUND_ENABLED);
    SetParamIfExist(sound.volume, node.attributes_, CSTR_SOUND_VOLUME);
    SetParamIfExist(sound.masterVolume, node.attributes_, CSTR_SOUND_MASTER_VOLUME);
    SetParamIfExist(sound.musicVolume, node.attributes_, CSTR_SOUND_MUSIC_VOLUME);
    SetParamIfExist(sound.sfxVolume, node.attributes_, CSTR_SOUND_SFX_VOLUME);
    SetParamIfExist(sound.dialogsVolume, node.attributes_, CSTR_SOUND_DIALOGS_VOLUME);
    SetParamIfExist(sound.barksVolume, node.attributes_, CSTR_SOUND_BARKS_VOLUME);
}

void Read(TreeNode& node, Params::Shadows& shadows)
{
    SetParamIfExist(shadows.isEnabled, node.attributes_, CSTR_SHADOWS_ENABLED);
    SetParamIfExist(shadows.distance, node.attributes_, CSTR_SHADOWS_VIEW_DISTANCE);
    SetParamIfExist(shadows.mapSize, node.attributes_, CSTR_SHADOWS_MAP_SIZE);
    SetParamIfExist(shadows.cascadesSize, node.attributes_, CSTR_CASCADE_SIZE);
    SetParamIfExist(shadows.firstCascadeDistance, node.attributes_, CSTR_CASCADE_FIRST_DISTANCE);
    SetParamIfExist(shadows.cascadeDistanceFunc, node.attributes_, CSTR_CASCADE_DISTANCE_FUNCTION);
    SetParamIfExist(shadows.useFullTrees, node.attributes_, CSTR_SHADOWS_USE_FULL_TREES);

    if (*shadows.cascadesSize < 1)
    {
        shadows.cascadesSize = 1;
        LOG_WARN << "Cascade size must be set minimum to 1";
    }
    if (*shadows.cascadesSize > Params::MAX_SHADOW_MAP_CASADES)
    {
        LOG_WARN << "Set to many cascades, limit is : " << Params::MAX_SHADOW_MAP_CASADES;
        shadows.cascadesSize = Params::MAX_SHADOW_MAP_CASADES;
    }
    if (shadows.firstCascadeDistance < 1.f)
    {
        shadows.firstCascadeDistance = 1.f;
    }
}

void Read(TreeNode& node, Params::Ssao& ssao)
{
    SetParamIfExist(ssao.isEnabled, node.attributes_, CSTR_ENABLED);
    SetParamIfExist(ssao.radius, node.attributes_, CSTR_SSSAO_RADIUS);
    SetParamIfExist(ssao.bias, node.attributes_, CSTR_SSSAO_BIAS);
    SetParamIfExist(ssao.resolutionDevider, node.attributes_, CSTR_RESOLUTION_DEVIDER);
}

void Read(TreeNode& node, Params::Lightshafts& param)
{
    SetParamIfExist(param.isEnabled, node.attributes_, CSTR_ENABLED);
    SetParamIfExist(param.resolutionDevider, node.attributes_, CSTR_RESOLUTION_DEVIDER);
}

void Read(TreeNode& node, Params::Particles& particles)
{
    SetParamIfExist(particles.useParticles, node.attributes_, CSTR_PARTICLES_ENABLED);
}

void Read(TreeNode& node, Params::Flora& flora)
{
    SetParamIfExist(flora.isEnabled, node.attributes_, CSTR_FLORA_ENABLED);
    SetParamIfExist(flora.viewDistance, node.attributes_, CSTR_FLORA_VIEW_DISTANCE);
}

void Read(TreeNode& node, Params::Water& water)
{
    if (node.attributes_.count(CSTR_WATER_TYPE))
        water.type = static_cast<Params::WaterType>(Utils::StringToInt(node.attributes_.at(CSTR_WATER_TYPE)));

    if (node.getChild(CSTR_WATER_REFLECTION))
    {
        SetParamIfExist(water.waterReflectionResolution, node.getChild(CSTR_WATER_REFLECTION)->attributes_,
                        CSTR_WATER_REFLECTION_WIDTH, CSTR_WATER_REFLECTION_HEIGHT);
    }
    if (node.getChild(CSTR_WATER_REFRACTION))
    {
        SetParamIfExist(water.waterRefractionResolution, node.getChild(CSTR_WATER_REFRACTION)->attributes_,
                        CSTR_WATER_REFRACTION_WIDTH, CSTR_WATER_REFRACTION_HEIGHT);
    }

    SetParamIfExist(water.renderDistance, node.attributes_, CSTR_RENDER_DISTANCE);
}

void Read(TreeNode& node, Params::Textures& textures)
{
    SetParamIfExist(textures.maxSize, node.attributes_, CSTR_TEXTURE_MAX_RESOLUTION_WIDTH, CSTR_TEXTURE_MAX_RESOLUTION_HEIGHT);
    SetParamIfExist(textures.maxClusterSize, node.attributes_, CSTR_TEXTURE_CLUSTER_MAX_RESOLUTION_WIDTH,
                    CSTR_TEXTURE_CLUSTER_MAX_RESOLUTION_HEIGHT);
    SetParamIfExist(textures.limitTextureSize, node.attributes_, CSTR_TEXTURE_SIZE_LIMIT);
    SetParamIfExist(textures.useAmbient, node.attributes_, CSTR_TEXTURE_AMBIENT);
    SetParamIfExist(textures.useDisplacement, node.attributes_, CSTR_TEXTURE_DISPLACEMENT);
    SetParamIfExist(textures.useDiffuse, node.attributes_, CSTR_TEXTURE_DIFFUSE);
    SetParamIfExist(textures.useNormal, node.attributes_, CSTR_TEXTURE_NORMAL);
    SetParamIfExist(textures.useSpecular, node.attributes_, CSTR_TEXTURE_SPECULAR);
    SetParamIfExist(textures.useRoughness, node.attributes_, CSTR_TEXTURE_ROUGHNESS);
    SetParamIfExist(textures.useMetallic, node.attributes_, CSTR_TEXTURE_METALLIC);
    SetParamIfExist(textures.useAmientOcclusion, node.attributes_, CSTR_TEXTURE_AMBIENT_OCCLUSION);
    SetParamIfExist(textures.useOpacity, node.attributes_, CSTR_TEXTURE_OPACITY);
}

void Read(TreeNode* node, Params::TerrainType& param)
{
    if (not node)
        return;

    std::from_string(node->value_, param);
}

void Read(TreeNode* node, Params::Terrain& param)
{
    if (not node)
        return;

    Read(node->getChild(CSTR_TERRAIN_RENDERER_TYPE), param.terrainType);

    uint32 resolutionDivideFactor{param.resolutionDivideFactor};
    Read(node->getChild(CSTR_TERRAIN_MESH_RESOLUTION_DIVIDER), resolutionDivideFactor);
    param.resolutionDivideFactor = resolutionDivideFactor;

    uint32 partsCount{param.meshPartsCount};
    Read(node->getChild(CSTR_TERRAIN_MESH_PARTS_COUNT), partsCount);
    param.meshPartsCount = partsCount;

}  // namespace GameEngine

void Read(TreeNode& node, Params::Renderer& renderer)
{
    auto presetStr = node.getAttributeValue(CSTR_PRESET);
    if (not presetStr.empty())
        renderer.preset = static_cast<Params::PresetSettings>(Utils::StringToInt(presetStr));

    renderer.type.fromString(node.getAttributeValue(CSTR_RENDERER_TYPE));
    SetParamIfExist(renderer.useInstanceRendering, node.attributes_, CSTR_USE_ENTITY_INSTANCED_GROUPING);
    SetParamIfExist(renderer.graphicsApi, node.attributes_, CSTR_GRAPHICS_API);
    SetParamIfExist(renderer.viewDistance, node.attributes_, CSTR_RENDERER_VIEW_DISTANCE);
    SetParamIfExist(renderer.exposure, node.attributes_, CSTR_EXPOSURE);
    SetParamIfExist(renderer.gamma, node.attributes_, CSTR_GAMMA);
    SetParamIfExist(renderer.normalMappingDistance, node.attributes_, CSTR_RENDERER_NORMALMAPPING_DISTANCE);
    SetParamIfExist(renderer.fpsLimt, node.attributes_, CSTR_RENDERER_FPS_LIMIT);
    SetParamIfExist(renderer.resolution, node.attributes_, CSTR_RENDERER_RESOLUTION_X, CSTR_RENDERER_RESOLUTION_Y);
    SetParamIfExist(renderer.lodDistance0, node.attributes_, CSTR_RENDERER_LOD0_DISTANCE);
    SetParamIfExist(renderer.lodDistance1, node.attributes_, CSTR_RENDERER_LOD1_DISTANCE);
    SetParamIfExist(renderer.lodDistance2, node.attributes_, CSTR_RENDERER_LOD2_DISTANCE);

    Read(node.getChild(CSTR_TERRAIN), renderer.terrain);

    if (auto child = node.getChild(CSTR_WATER))
        Read(*child, renderer.water);
    if (auto child = node.getChild(CSTR_FLORA))
        Read(*child, renderer.flora);
    if (auto child = node.getChild(CSTR_SHADOWS))
        Read(*child, renderer.shadows);
    if (auto child = node.getChild(CSTR_SSSAO))
        Read(*child, renderer.ssao);
    if (auto child = node.getChild(CSTR_LIGHT_SHAFTS))
        Read(*child, renderer.lightshafts);
    if (auto child = node.getChild(CSTR_TEXTURES))
        Read(*child, renderer.textures);
    if (auto child = node.getChild(CSTR_PARTICLES))
        Read(*child, renderer.particles);
}

void Read(TreeNode& node, Params::Files& files)
{
    if (auto child = node.getChild(CSTR_DATA_LOCATION))
    {
        files.setDataPath(child->value_);
    };
    if (auto child = node.getChild(CSTR_SHADER_LOCATION))
    {
        files.setShaderPath(child->value_);
    };
    if (auto child = node.getChild(CSTR_LOADING_SCREEN_BACKGROUND))
    {
        files.setLoadingBackgroundPath(child->value_);
    };
    if (auto child = node.getChild(CSTR_LOADING_SCREEN_BACKGROUND_AUDIO))
    {
        files.setLoadingBackgroundAudioPath(child->value_);
    };
    if (auto child = node.getChild(CSTR_LOADING_SCREEN_CIRCLE))
    {
        files.setLoadingCirclePath(child->value_);
    };
    if (auto child = node.getChild(CSTR_QUESTS_FILE_PATH))
    {
        files.setQuestsFile(child->value_);
    };
    if (auto child = node.getChild(CSTR_DIALOG_GUI_FILE_PATH))
    {
        files.setDialogGuiPath(child->value_);
    };
}

void Read(TreeNode* node, Params::LineMeshVisualizatorParams& params)
{
    if (not node)
        return;

    if (node->attributes_.count(CSTR_USE_WORKER) > 0)
    {
        params.useWorkredToUpdateVisualization_ = Utils::StringToBool(node->attributes_.at(CSTR_USE_WORKER));
    }

    if (node->attributes_.count(CSTR_REFRESH_STEP_DOWN) > 0)
    {
        params.refreshRateStepDown_ = static_cast<uint32>(Utils::StringToInt(node->attributes_.at(CSTR_REFRESH_STEP_DOWN)));
    }
}

void Read(TreeNode* node, Params::DebugParams& params)
{
    if (not node)
        return;

    auto pvNode = node->getChild(CSTR_LINE_MESH_VISUALIZATION_PARAMS);
    if (pvNode)
        Read(pvNode, params.linemeshVisualizator);

    auto loggingNode = node->getChild(CSTR_LOGGING_LVL);
    if (loggingNode)
    {
        params.logLvl = Params::paramFromString(loggingNode->value_);
    }

    auto showRenderInfoNode = node->getChild(CSTR_SHOW_RENDER_INFO);
    if (showRenderInfoNode)
    {
        params.showRenderInfo = Utils::StringToBool(showRenderInfoNode->value_);
    }

    if (auto child = node->getChild(CSTR_GENERATE_DEBUG_NORMAL_MESHES))
    {
        params.generateDebugNormalsMeshes = Utils::StringToBool(child->value_);
    }

    auto showRenderTimersNode = node->getChild(CSTR_SHOW_RENDER_TIMERS);
    if (showRenderTimersNode)
    {
        params.showRenderersTimers = Utils::StringToBool(showRenderTimersNode->value_);
    }

    ::Read(node->getChild(CSTR_DEBUG_RENDER_DISTANCE), params.debugRendererDistance);
    ::Read(node->getChild(CSTR_DEBUG_VISUALIZATION_OF_TERRAIN_SHAPE), params.visualizationTerrainShapeInPhysicsDebugDraw);
}

void ReadConfiguration(GlobalConfiguration& configuration, const std::filesystem::path& filename)
{
    Utils::XmlReader xmlReader;
    if (!xmlReader.Read(filename))
        return;

    if (xmlReader.Get(CSTR_WINDOW))
        Read(*xmlReader.Get(CSTR_WINDOW), configuration.window);
    if (xmlReader.Get(CSTR_SOUND))
        Read(*xmlReader.Get(CSTR_SOUND), configuration.sound);
    if (xmlReader.Get(CSTR_RENDERER))
        Read(*xmlReader.Get(CSTR_RENDERER), configuration.renderer);
    if (xmlReader.Get(CSTR_DEBUG_PARAMS))
        Read(xmlReader.Get(CSTR_DEBUG_PARAMS), configuration.debugParams);

    if (xmlReader.Get(CSTR_ENABLE_BINARY_LOADING))
        configuration.useBinaryLoading = Utils::StringToBool(xmlReader.Get(CSTR_ENABLE_BINARY_LOADING)->value_);
}

void ReadConfiguration(LocalConfiguration& configuration, const std::filesystem::path& filename)
{
    Utils::XmlReader xmlReader;
    if (not xmlReader.Read(filename))
        return;

    if (xmlReader.Get(CSTR_FILES))
        Read(*xmlReader.Get(CSTR_FILES), configuration.files);
}

void ReadConfigFromFile(GlobalConfiguration& config)
{
    if (not config.filename.empty())
    {
        LOG_DEBUG << "GlobalConfiguration already read. Skip";
        return;
    }

    auto filename = getConfigFile();
    LOG_DEBUG << filename;

    if (Utils::CheckFileExist(filename))
    {
        ReadConfiguration(config, filename);
    }
    else
    {
        WriteConfigurationToFile(config);
    }

    config.filename = filename.string();

    if (config.debugParams.logLvl != LoggingLvl::None)
    {
        CLogger::Instance().EnableLogs(EngineConf.debugParams.logLvl);
        CLogger::Instance().UseAsyncLogging(false);
        std::cout << "LoggingLvl: " << magic_enum::enum_name(EngineConf.debugParams.logLvl.get()) << std::endl;
    }
}

void ReadConfigFromFile(LocalConfiguration& config, const std::filesystem::path& filename)
{
    LOG_DEBUG << filename;
    if (not config.filename.empty())
    {
        LOG_DEBUG << "LocalConfiguration already read. Skip";
        return;
    }

    if (Utils::CheckFileExist(filename))
    {
        ReadConfiguration(config, filename);
    }
    else
    {
        WriteConfigurationToFile(config, filename);
    }

    config.filename = filename.string();
}
}  // namespace GameEngine
