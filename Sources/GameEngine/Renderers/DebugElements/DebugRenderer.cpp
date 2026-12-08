#include "DebugRenderer.h"

#include <Common/Transform.h>
#include <Containers/Variant.h>
#include <Logger/Log.h>
#include <Math/GLM/GLMUtils.h>
#include <Types.h>

#include <algorithm>
#include <numbers>
#include <variant>
#include <vector>

#include "GameEngine/Camera/ICamera.h"
#include "GameEngine/Components/Controllers/AI/AIController.h"
#include "GameEngine/Components/Gameplay/Attack/MeleeAttackComponent.h"
#include "GameEngine/Components/Gameplay/Attack/WeaponComponent.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
#include "GameEngine/Components/Renderer/Terrain/TerrainMeshRendererComponent.h"
#include "GameEngine/Components/Renderer/Terrain/TerrainRendererComponent.h"
#include "GameEngine/Components/Renderer/Trees/TreeRendererComponent.h"
#include "GameEngine/DebugTools/Common/MouseUtils.h"
#include "GameEngine/Engine/Configuration.h"
#include "GameEngine/Renderers/RendererContext.h"
#include "GameEngine/Resources/IGpuResourceLoader.h"
#include "GameEngine/Resources/Models/BoundingBox.h"
#include "GameEngine/Resources/Models/Model.h"
#include "GameEngine/Resources/ShaderBuffers/ShaderBuffersBindLocations.h"
#include "GameEngine/Scene/Navigation/GridNavigation.h"
#include "GameEngine/Scene/Navigation/NavigationManager.h"
#include "GameEngine/Scene/Scene.hpp"
#include "Utils/Utils.h"
#include "glm/geometric.hpp"

namespace GameEngine
{
namespace
{
struct ColorBuffer
{
    AlignWrapper<vec4> color;
};
GraphicsApi::LineMesh BuildSocketsDebugMesh(const std::vector<vec3>& worldSocketsPos, float radius, const vec3& color)
{
    GraphicsApi::LineMesh mesh;

    if (worldSocketsPos.empty())
    {
        return mesh;
    }

    const int segments = 12;
    const float pi     = std::numbers::pi_v<float>;

    size_t verticesPerSphere = static_cast<size_t>(segments) * 3 * 2;
    mesh.positions_.reserve(worldSocketsPos.size() * verticesPerSphere * 3);
    mesh.colors_.reserve(worldSocketsPos.size() * verticesPerSphere * 3);

    auto addLine = [&mesh, &color](const vec3& p1, const vec3& p2) -> void
    {
        mesh.positions_.push_back(p1.x);
        mesh.positions_.push_back(p1.y);
        mesh.positions_.push_back(p1.z);
        mesh.positions_.push_back(p2.x);
        mesh.positions_.push_back(p2.y);
        mesh.positions_.push_back(p2.z);

        for (int i = 0; i < 2; ++i)
        {
            mesh.colors_.push_back(color.x);
            mesh.colors_.push_back(color.y);
            mesh.colors_.push_back(color.z);
        }
    };

    for (const vec3& offset : worldSocketsPos)
    {
        for (int i = 0; i < segments; ++i)
        {
            float a1 = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * pi;
            float a2 = (static_cast<float>(i + 1) / static_cast<float>(segments)) * 2.0f * pi;

            float s1 = std::sin(a1) * radius;
            float c1 = std::cos(a1) * radius;
            float s2 = std::sin(a2) * radius;
            float c2 = std::cos(a2) * radius;

            addLine(offset + vec3{c1, 0.0f, s1}, offset + vec3{c2, 0.0f, s2});
            addLine(offset + vec3{c1, s1, 0.0f}, offset + vec3{c2, s2, 0.0f});
            addLine(offset + vec3{0.0f, c1, s1}, offset + vec3{0.0f, c2, s2});
        }
    }

    return mesh;
}
GraphicsApi::LineMesh CreateLineMeshFromPath(const std::vector<vec3>& path, const vec3& color = vec3(0, 1, 0))
{
    GraphicsApi::LineMesh mesh;
    if (path.size() < 2)
        return mesh;

    for (size_t i = 0; i < path.size() - 1; ++i)
    {
        mesh.positions_.push_back(path[i].x);
        mesh.positions_.push_back(path[i].y + 0.2f);
        mesh.positions_.push_back(path[i].z);

        mesh.positions_.push_back(path[i + 1].x);
        mesh.positions_.push_back(path[i + 1].y + 0.2f);
        mesh.positions_.push_back(path[i + 1].z);

        for (int j = 0; j < 2; ++j)
        {
            mesh.colors_.push_back(color.r);
            mesh.colors_.push_back(color.g);
            mesh.colors_.push_back(color.b);
        }
    }
    return mesh;
}
GraphicsApi::LineMesh CreateLineMeshFromGrid(const ICamera* camera, const std::vector<NavNode>& nodes, int width, int height,
                                             float cellSize, const vec3& origin)
{
    GraphicsApi::LineMesh mesh;
    vec3 blockedColor(1.0f, 0.0f, 0.0f);   // Czerwony dla zablokowanych
    vec3 walkableColor(0.2f, 0.2f, 0.2f);  // Ciemnoszary dla wolnych

    for (int z = 0; z < height; ++z)
    {
        for (int x = 0; x < width; ++x)
        {
            int idx    = z * width + x;
            auto color = nodes[idx].IsWalkable() ? walkableColor : blockedColor;

            // if (nodes[idx].isWalkable)
            //     continue;

            float worldX = origin.x + x * cellSize;
            float worldZ = origin.z + z * cellSize;
            float y      = nodes[idx].height + 0.1f;

            float viewDistance = EngineConf.debugParams.debugRendererDistance;
            if (glm::distance2(vec3(worldX, y, worldZ), camera->GetPosition()) > viewDistance * viewDistance)
            {
                continue;
            }

            float h = cellSize * 0.4f;

            // Linia 1 (X)
            mesh.positions_.insert(mesh.positions_.end(), {worldX - h, y, worldZ, worldX + h, y, worldZ});
            // Linia 2 (Z)
            mesh.positions_.insert(mesh.positions_.end(), {worldX, y, worldZ - h, worldX, y, worldZ + h});

            for (int j = 0; j < 4; ++j)
            {
                mesh.colors_.push_back(color.r);
                mesh.colors_.push_back(color.g);
                mesh.colors_.push_back(color.b);
            }
        }
    }
    return mesh;
}
GraphicsApi::LineMesh CreateTerrainBrushCircle(const glm::vec3& center, float radius, int segments, const glm::vec4& color)
{
    GraphicsApi::LineMesh mesh;

    // Zabezpieczenie przed zbyt małą liczbą segmentów
    if (segments < 3)
        segments = 3;

    // Generujemy punkty okręgu
    std::vector<glm::vec3> points;
    for (int i = 0; i < segments; ++i)
    {
        // Obliczamy kąt dla danego punktu (w radianach)
        float angle = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * 3.14159265359f;

        // Obliczamy pozycję w lokalnej płaszczyźnie XZ i dodajemy środek (center)
        float x = center.x + std::cos(angle) * radius;
        float z = center.z + std::sin(angle) * radius;
        float y = center.y;  // Wysokość pędzla (możesz tu dodać lekki offset +0.01f, żeby nie przenikał terenu)

        points.push_back(glm::vec3(x, y, z));
    }

    // Łączymy punkty w krawędzie (GL_LINES)
    for (int i = 0; i < segments; ++i)
    {
        // Punkt bieżący
        glm::vec3 p1 = points[i];
        // Punkt następny (z domknięciem pętli do punktu 0)
        glm::vec3 p2 = points[(i + 1) % segments];

        // Dodajemy pierwszą połowę linii (p1)
        mesh.positions_.push_back(p1.x);
        mesh.positions_.push_back(p1.y);
        mesh.positions_.push_back(p1.z);

        mesh.colors_.push_back(color.r);
        mesh.colors_.push_back(color.g);
        mesh.colors_.push_back(color.b);
        mesh.colors_.push_back(color.a);

        // Dodajemy drugą połowę linii (p2)
        mesh.positions_.push_back(p2.x);
        mesh.positions_.push_back(p2.y);
        mesh.positions_.push_back(p2.z);

        mesh.colors_.push_back(color.r);
        mesh.colors_.push_back(color.g);
        mesh.colors_.push_back(color.b);
        mesh.colors_.push_back(color.a);
    }

    return mesh;
}
GraphicsApi::LineMesh CreateLineMeshFromBoundingBox(const GameEngine::BoundingBox& box, const glm::vec3& color = glm::vec3(1.0f))
{
    GraphicsApi::LineMesh mesh;

    // 8 wierzchołków AABB
    glm::vec3 min = box.min();
    glm::vec3 max = box.max();

    std::vector<glm::vec3> vertices = {
        {min.x, min.y, min.z},  // 0
        {max.x, min.y, min.z},  // 1
        {max.x, max.y, min.z},  // 2
        {min.x, max.y, min.z},  // 3
        {min.x, min.y, max.z},  // 4
        {max.x, min.y, max.z},  // 5
        {max.x, max.y, max.z},  // 6
        {min.x, max.y, max.z}   // 7
    };

    // 12 krawędzi AABB, każda jako dwa wierzchołki
    std::vector<std::pair<int, int>> edges = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},  // dolna płaszczyzna
        {4, 5}, {5, 6}, {6, 7}, {7, 4},  // górna płaszczyzna
        {0, 4}, {1, 5}, {2, 6}, {3, 7}   // pionowe krawędzie
    };

    // wypełniamy LineMesh
    for (auto& e : edges)
    {
        glm::vec3 v0 = vertices[e.first];
        glm::vec3 v1 = vertices[e.second];

        // pozycje
        mesh.positions_.push_back(v0.x);
        mesh.positions_.push_back(v0.y);
        mesh.positions_.push_back(v0.z);
        mesh.positions_.push_back(v1.x);
        mesh.positions_.push_back(v1.y);
        mesh.positions_.push_back(v1.z);

        // kolory
        for (int i = 0; i < 2; i++)
        {
            mesh.colors_.push_back(color.r);
            mesh.colors_.push_back(color.g);
            mesh.colors_.push_back(color.b);
        }
    }

    return mesh;
}
GraphicsApi::LineMesh CreateWorldSpaceBoundingBox(const glm::mat4& worldTransform, const glm::vec4& color)
{
    GraphicsApi::LineMesh mesh;

    glm::vec3 localV[8] = {{-0.5f, -0.5f, -0.5f}, {0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, -0.5f}, {-0.5f, 0.5f, -0.5f},
                           {-0.5f, -0.5f, 0.5f},  {0.5f, -0.5f, 0.5f},  {0.5f, 0.5f, 0.5f},  {-0.5f, 0.5f, 0.5f}};

    glm::vec3 worldV[8];
    for (int i = 0; i < 8; ++i)
    {
        worldV[i] = glm::vec3(worldTransform * glm::vec4(localV[i], 1.0f));
    }

    std::vector<int> indices = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6, 6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};

    for (int idx : indices)
    {
        mesh.positions_.push_back(worldV[idx].x);
        mesh.positions_.push_back(worldV[idx].y);
        mesh.positions_.push_back(worldV[idx].z);

        // Kolory
        mesh.colors_.push_back(color.r);
        mesh.colors_.push_back(color.g);
        mesh.colors_.push_back(color.b);
        mesh.colors_.push_back(color.a);
    }

    return mesh;
}
GraphicsApi::LineMesh MakeRayLineMesh(const glm::vec3& cameraPos, const glm::vec3& rayDir, float length = 100.0f,
                                      int segments = 10, const glm::vec3& color = glm::vec3(1.0f, 1.0f, 0.0f))
{
    GraphicsApi::LineMesh mesh;

    glm::vec3 dir  = glm::normalize(rayDir);
    glm::vec3 step = dir * (length / segments);

    for (int i = 0; i < segments; ++i)
    {
        glm::vec3 p0 = cameraPos + step * float(i);
        glm::vec3 p1 = cameraPos + step * float(i + 1);

        mesh.positions_.insert(mesh.positions_.end(), {p0.x, p0.y, p0.z, p1.x, p1.y, p1.z});

        mesh.colors_.insert(mesh.colors_.end(), {color.r, color.g, color.b, color.r, color.g, color.b});
    }
    return mesh;
}
GraphicsApi::LineMesh appendLineMesh(const GraphicsApi::LineMesh& lineMesh1, const GraphicsApi::LineMesh& lineMesh2)
{
    GraphicsApi::LineMesh result = lineMesh1;
    result.positions_.insert(result.positions_.end(), lineMesh2.positions_.begin(), lineMesh2.positions_.end());
    result.colors_.insert(result.colors_.end(), lineMesh2.colors_.begin(), lineMesh2.colors_.end());
    return result;
}
}  // namespace
DebugObject::DebugObject(GraphicsApi::IGraphicsApi& graphicsApi, Model& model, common::Transform& transform)
    : graphicsApi_(graphicsApi)
    , model_(model)
    , transform_(transform)
    , toUpdate_(true)
{
}
DebugObject::~DebugObject()
{
    if (perObjectBufferId)
        graphicsApi_.DeleteShaderBuffer(*perObjectBufferId);
}
void DebugObject::CreateBuffer()
{
    LOG_DEBUG << "perObjectBufferId";
    perObjectBufferId =
        graphicsApi_.CreateShaderBuffer(PER_OBJECT_UPDATE_BIND_LOCATION, sizeof(PerObjectUpdate), GraphicsApi::DrawFlag::Dynamic);

    LOG_DEBUG << "perObjectBufferId";
    transform_.TakeSnapShoot();
    buffer.TransformationMatrix = transform_.GetMatrix();
    UpdateBuffer();
    toUpdate_ = false;

    transform_.SubscribeOnChange(
        [&](const common::Transform&)
        {
            buffer.TransformationMatrix = graphicsApi_.PrepareMatrixToLoad(transform_.CalculateCurrentMatrix());
            toUpdate_                   = true;
        });
}
void DebugObject::UpdateBuffer()
{
    if (perObjectBufferId)
    {
        graphicsApi_.UpdateShaderBuffer(*perObjectBufferId, &buffer);
        toUpdate_ = false;
    }
}
void DebugObject::BindBuffer() const
{
    if (perObjectBufferId)
    {
        graphicsApi_.BindShaderBuffer(*perObjectBufferId);
    }
}

DebugRenderer::DebugRenderer(Physics::IPhysicsApi& physicsApi, RendererContext& rendererContext,
                             Utils::Thread::IThreadSync& threadSync)
    : rendererContext_(rendererContext)
    , physicsApi_(physicsApi)
    , physicsVisualizator_(rendererContext.graphicsApi_, threadSync)
    , boundingBoxVisualizator_(rendererContext.graphicsApi_, threadSync)
    , rayVisualizator_(rendererContext.graphicsApi_, threadSync)
    , selectionViewer_(rendererContext.graphicsApi_, threadSync)
    , brushVisualization_(rendererContext.graphicsApi_, threadSync)
    , navMeshVisualization_(rendererContext.graphicsApi_, threadSync)
    , debugObjectShader_(rendererContext.graphicsApi_, GraphicsApi::ShaderProgramType::DebugObject)
    , gridShader_(rendererContext.graphicsApi_, GraphicsApi::ShaderProgramType::Grid)
    , debugNormalShader_(rendererContext.graphicsApi_, GraphicsApi::ShaderProgramType::DebugNormal)
    , textureShader_(rendererContext.graphicsApi_, GraphicsApi::ShaderProgramType::Texture)
{
}

DebugRenderer::~DebugRenderer()
{
    LOG_DEBUG << "";
    if (showPhycicsVisualizationSubId)
    {
        EngineConf.debugParams.showPhycicsVisualization.unsubscribe(*showPhycicsVisualizationSubId);
        showPhycicsVisualizationSubId.reset();
    }

    cleanUp();
}

void DebugRenderer::init()
{
    physicsVisualizator_.Init();
    navMeshVisualization_.Init();
    boundingBoxVisualizator_.Init();
    rayVisualizator_.Init();
    debugObjectShader_.Init();
    gridShader_.Init();
    debugNormalShader_.Init();
    textureShader_.Init();
    selectionViewer_.Init();
    brushVisualization_.Init();

    physicsVisualizator_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            auto camera = rendererContext_.scene_->GetCameraManager().GetMainCamera();
            if (camera)
                return physicsApi_.DebugDraw(camera->GetPosition());

            static GraphicsApi::LineMesh result;
            return result;
        });

    brushVisualization_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            static GraphicsApi::LineMesh result;
            result.positions_.clear();
            result.colors_.clear();

            auto lineMesh = CreateTerrainBrushCircle(brushPos, brushRadius, 12, vec4(1, 0, 0, 1.f));
            result        = appendLineMesh(result, lineMesh);
            return result;
        });

    selectionViewer_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            static GraphicsApi::LineMesh result;
            result.positions_.clear();
            result.colors_.clear();

            if (objectSelection)
            {
                auto rcs = objectSelection->GetComponents<Components::RendererComponent>();
                if (not rcs.empty())
                {
                    for (auto& rc : rcs)
                    {
                        auto lineMesh = CreateLineMeshFromBoundingBox(rc->getWorldSpaceBoundingBox(), vec4(1, 0, 0, 1.f));
                        result        = appendLineMesh(result, lineMesh);
                    }
                }
                else if (auto rc = objectSelection->GetComponent<Components::TreeRendererComponent>())
                {
                    auto lineMesh = CreateLineMeshFromBoundingBox(rc->GetWorldBoundingBox(), vec4(1, 0, 0, 1.f));
                    result        = appendLineMesh(result, lineMesh);
                }
                else
                {
                    auto lineMesh = CreateWorldSpaceBoundingBox(objectSelection->GetWorldTransform().CalculateCurrentMatrix(),
                                                                vec4(1, 0, 0, 1.f));
                    result        = appendLineMesh(result, lineMesh);
                }

                if (auto aic = objectSelection->GetComponent<Components::AIController>())
                {
                    auto lineMesh = CreateLineMeshFromPath(aic->getCurrentPath());
                    result        = appendLineMesh(result, lineMesh);
                }

                if (auto weapon = objectSelection->GetComponent<Components::WeaponComponent>())
                {
                    auto positions = weapon->GetWorldSocketPositions();

                    if (not positions.empty())
                    {
                        auto lineMesh = BuildSocketsDebugMesh(positions, weapon->radius, Color(0.f, 1.f, 0.f, 1.f).xyz());
                        result        = appendLineMesh(result, lineMesh);
                    }
                }

                if (auto meleAttackComponent = objectSelection->GetComponent<Components::MeleeAttackComponent>())
                {
                    auto positions = meleAttackComponent->GetWorldSocketPositions();

                    if (not positions.empty())
                    {
                        auto lineMesh =
                            BuildSocketsDebugMesh(positions, meleAttackComponent->unarmedRadius, Color(0.f, 1.f, 0.f, 1.f).xyz());
                        result = appendLineMesh(result, lineMesh);
                    }
                }
            }

            return result;
        });

    boundingBoxVisualizator_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);
            static GraphicsApi::LineMesh result;
            result.positions_.clear();
            result.colors_.clear();

            for (auto& [_, infos] : meshDebugInfoSubscribers_)
            {
                for (auto& info : infos)
                {
                    static const vec3 color(1, 0, 0);
                    auto lineMesh = std::visit(
                        visitor{[](const Components::RendererComponent* rc)
                                {
                                    if (not rc)
                                        return GraphicsApi::LineMesh{};
                                    return CreateLineMeshFromBoundingBox(rc->getWorldSpaceBoundingBox(), color);
                                },
                                [](const Components::TreeRendererComponent* trc)
                                {
                                    if (not trc)
                                        return GraphicsApi::LineMesh{};
                                    return CreateLineMeshFromBoundingBox(trc->GetWorldBoundingBox(), color);
                                },
                                [](const Components::TerrainRendererComponent* tc)
                                {
                                    if (tc and tc->GetRendererType() != Components::TerrainRendererComponent::RendererType::Mesh)
                                        return GraphicsApi::LineMesh{};

                                    GraphicsApi::LineMesh result;
                                    for (const auto& bb : tc->GetMeshTerrain()->getMeshesBoundingBoxes())
                                    {
                                        result = appendLineMesh(result, CreateLineMeshFromBoundingBox(bb, color));
                                    }
                                    return result;
                                }},
                        info.component);

                    result = appendLineMesh(result, lineMesh);
                }
            }
            return result;
        });

    navMeshVisualization_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            static GraphicsApi::LineMesh result;
            result.positions_.clear();
            result.colors_.clear();

            if (navigationManager)
            {
                if (auto provider = navigationManager->GetNavigationProvider())
                {
                    if (auto gridProvider = std::dynamic_pointer_cast<GameEngine::GridNavigation>(provider))
                    {
                        auto camera = rendererContext_.scene_->GetCameraManager().GetMainCamera();

                        gridProvider->ReadNodes(
                            [&](const std::vector<NavNode>& nodes)
                            {
                                result = CreateLineMeshFromGrid(camera, nodes, gridProvider->GetWidth(),
                                                                gridProvider->GetHeight(), gridProvider->GetCellSize(),
                                                                gridProvider->GetOrigin());
                            });
                    }
                }
            }
            return result;
        });

    rayVisualizator_.SetMeshCreationFunction(
        [&]() -> const GraphicsApi::LineMesh&
        {
            static GraphicsApi::LineMesh result;

            auto camera = rendererContext_.scene_->GetCameraManager().GetMainCamera();
            if (not camera)
            {
                return result;
            }
            auto ray =
                CalculateMouseRay(*camera, rendererContext_.scene_->getEngineContext()->GetInputManager().GetMousePosition());

            result = MakeRayLineMesh(camera->GetPosition(), ray.direction, 100.f, 1);
            LOG_DEBUG << "CamPos: " << camera->GetPosition() << " rayDir: " << ray.direction;
            return result;
        });

    gridPerObjectUpdateBufferId_ = rendererContext_.graphicsApi_.CreateShaderBuffer(
        PER_OBJECT_UPDATE_BIND_LOCATION, sizeof(PerObjectUpdate), GraphicsApi::DrawFlag::Dynamic);

    if (gridPerObjectUpdateBufferId_)
    {
        PerObjectUpdate gridPerObjectUpdate;
        gridPerObjectUpdate.TransformationMatrix = Utils::CreateTransformationMatrix(vec3(0), DegreesVec3(-90, 0, 0), vec3(100));
        rendererContext_.graphicsApi_.UpdateShaderBuffer(*gridPerObjectUpdateBufferId_, &gridPerObjectUpdate);
    }
    else
    {
        LOG_ERROR << "gridPerObjectUpdateBufferId_ error!";
    }

    texturePerObjectUpdateBufferId_ = rendererContext_.graphicsApi_.CreateShaderBuffer(
        PER_OBJECT_UPDATE_BIND_LOCATION, sizeof(PerObjectUpdate), GraphicsApi::DrawFlag::Dynamic);

    if (texturePerObjectUpdateBufferId_)
    {
        PerObjectUpdate gridPerObjectUpdate;
        gridPerObjectUpdate.TransformationMatrix = Utils::CreateTransformationMatrix(vec3(0), DegreesVec3(0), vec3(1));
        rendererContext_.graphicsApi_.UpdateShaderBuffer(*texturePerObjectUpdateBufferId_, &gridPerObjectUpdate);
    }
    else
    {
        LOG_ERROR << "texturePerObjectUpdateBufferId_ error!";
    }

    textureColorBufferId_ = rendererContext_.graphicsApi_.CreateShaderBuffer(PER_MESH_OBJECT_BIND_LOCATION, sizeof(ColorBuffer),
                                                                             GraphicsApi::DrawFlag::Dynamic);
    if (textureColorBufferId_)
    {
        ColorBuffer b;
        b.color = vec4(1.f);
        rendererContext_.graphicsApi_.UpdateShaderBuffer(*textureColorBufferId_, &b);
    }

    meshDebugPerObjectBufferId_ = rendererContext_.graphicsApi_.CreateShaderBuffer(
        PER_OBJECT_UPDATE_BIND_LOCATION, sizeof(PerObjectUpdate), GraphicsApi::DrawFlag::Dynamic);

    showPhycicsVisualizationSubId = EngineConf.debugParams.showPhycicsVisualization.subscribeForChange(
        [this]()
        {
            if (EngineConf.debugParams.showPhycicsVisualization)
            {
                AddState(DebugRenderer::RenderState::Physics);
            }
            else
            {
                RemoveState(DebugRenderer::RenderState::Physics);
            }
        });

    LOG_DEBUG << "Debug renderer initilized.";
}

void DebugRenderer::reloadShaders()
{
    debugObjectShader_.Reload();
    gridShader_.Reload();
    physicsVisualizator_.ReloadShader();
    navMeshVisualization_.ReloadShader();
    boundingBoxVisualizator_.ReloadShader();
    rayVisualizator_.ReloadShader();
    debugNormalShader_.Reload();
    selectionViewer_.ReloadShader();
    brushVisualization_.ReloadShader();
}

void DebugRenderer::render()
{
    rendererContext_.graphicsApi_.DisableDepthTest();
    rendererContext_.graphicsApi_.DisableDepthMask();
    rendererContext_.graphicsApi_.DisableCulling();

    for (auto state : states_)
    {
        switch (state)
        {
            case RenderState::Physics:
                physicsVisualizator_.Render();
                break;
            case RenderState::BoundingBox:
                boundingBoxVisualizator_.Render();
                break;
            case RenderState::Ray:
                rayVisualizator_.Render();
                break;
            case RenderState::ViewSelection:
                selectionViewer_.Render();
                break;
            case RenderState::BrushVisualization:
                brushVisualization_.Render();
                break;
            case RenderState::NavMesh:
                navMeshVisualization_.Render();
                break;
            case RenderState::Normals:
                DrawNormals();
                break;
            case RenderState::Grid:
                DrawGrid();
                break;
            case RenderState::Objects:
                DrawDebugObjects();
                break;
        }
    }

    renderTextures(texturesToRender);
}

void DebugRenderer::clear()
{
    states_.clear();
    objectSelection   = nullptr;
    navigationManager = nullptr;
    clearDebugObjects();
}

void DebugRenderer::subscribe(GameObject& gameObject)
{
    std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);
    auto terrain = gameObject.GetComponent<Components::TerrainRendererComponent>();

    if (terrain and terrain->GetRendererType() == Components::TerrainRendererComponent::RendererType::Mesh)
    {
        auto terrainMeshComponent = terrain->GetMeshTerrain();
        if (terrainMeshComponent)
        {
            meshDebugInfoSubscribers_.insert(
                {gameObject.GetId(),
                 {{.gameObject = gameObject, .modelWrapper = terrainMeshComponent->GetModel(), .component = terrain}}});
        }
    }
    auto rcs = gameObject.GetComponents<Components::RendererComponent>();

    std::vector<DebugMeshInfo> infos;
    for (auto rc : rcs)
    {
        infos.push_back({.gameObject = gameObject, .modelWrapper = rc->GetModelWrapper(), .component = rc});
    }

    meshDebugInfoSubscribers_.insert({gameObject.GetId(), infos});

    auto trc = gameObject.GetComponent<Components::TreeRendererComponent>();

    if (trc)
    {
        meshDebugInfoSubscribers_.insert(
            {gameObject.GetId(), {{.gameObject = gameObject, .modelWrapper = trc->GetTrunkModel(), .component = trc}}});
    }
}

void DebugRenderer::unSubscribe(GameObject& gameObject)
{
    std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);

    auto iter = meshDebugInfoSubscribers_.find(gameObject.GetId());

    if (iter != meshDebugInfoSubscribers_.end())
    {
        meshDebugInfoSubscribers_.erase(iter);
    }

    if (objectSelection and objectSelection->GetId() == gameObject.GetId())
    {
        objectSelection = nullptr;
        RemoveState(RenderState::ViewSelection);
    }
}

void DebugRenderer::unSubscribe(const Components::IComponent& inputComponent)
{
    std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);
    std::vector<uint32> toRemove;
    for (auto& [id, debugInfos] : meshDebugInfoSubscribers_)
    {
        auto iter = std::find_if(
            debugInfos.begin(), debugInfos.end(),
            [&inputComponent](const auto& debugInfo)
            {
                return std::visit(visitor{[&inputComponent](const auto* component) { return component == &inputComponent; }},
                                  debugInfo.component);
            });

        if (iter != debugInfos.end())
        {
            debugInfos.erase(iter);
        }

        if (debugInfos.empty())
        {
            toRemove.push_back(id);
        }
    }

    for (auto id : toRemove)
    {
        meshDebugInfoSubscribers_.erase(id);
    }

    const auto& gameObject = inputComponent.getParentGameObject();
    if (objectSelection and objectSelection->GetId() == gameObject.GetId())
    {
        objectSelection = nullptr;
        RemoveState(RenderState::ViewSelection);
    }
}

void DebugRenderer::unSubscribeAll()
{
    std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);
    meshDebugInfoSubscribers_.clear();
    objectSelection = nullptr;
    RemoveState(RenderState::ViewSelection);
}

void DebugRenderer::renderTextures(const std::vector<GraphicsApi::ID>& textures)
{
    if (texturePerObjectUpdateBufferId_ and not textures.empty())
    {
        rendererContext_.graphicsApi_.DisableDepthTest();
        textureShader_.Start();
        rendererContext_.graphicsApi_.BindShaderBuffer(*texturePerObjectUpdateBufferId_);
        rendererContext_.graphicsApi_.BindShaderBuffer(*textureColorBufferId_);
        float i = 0;
        const vec2 size(0.25f);
        rendererContext_.graphicsApi_.ActiveTexture(0);
        for (auto& textureId : textures)
        {
            if (textureId)
            {
                auto pos = vec3(-.99f + (size.x), .99f - size.y - (2.f * size.y * i), 0);
                PerObjectUpdate gridPerObjectUpdate;
                gridPerObjectUpdate.TransformationMatrix = rendererContext_.graphicsApi_.PrepareMatrixToLoad(
                    Utils::CreateTransformationMatrix(pos, size * vec2(-1, -1), DegreesFloat(-180.f)));
                rendererContext_.graphicsApi_.UpdateShaderBuffer(*texturePerObjectUpdateBufferId_, &gridPerObjectUpdate);

                rendererContext_.graphicsApi_.BindTexture(*textureId);
                rendererContext_.graphicsApi_.RenderQuad();
                ++i;
            }
        }
        textureShader_.Stop();
        rendererContext_.graphicsApi_.EnableDepthTest();
    }
}

void DebugRenderer::AddDebugObject(Model& model, common::Transform& transform)
{
    std::lock_guard<std::mutex> lk(debugObjectsMutex_);
    debugObjects_.emplace_back(rendererContext_.graphicsApi_, model, transform);
    toCreateDebugObjects_.push_back(&debugObjects_.back());
}

void DebugRenderer::Enable()
{
    if (stashedStates_.empty())
    {
        states_ = {RenderState::Objects /*, RenderState::Grid*/};
    }
    else
    {
        states_ = stashedStates_;
    }
}

void DebugRenderer::Disable()
{
    stashedStates_ = states_;
    states_.clear();
}

bool DebugRenderer::IsEnable() const
{
    return not states_.empty();
}

bool DebugRenderer::IsStateEnabled(DebugRenderer::RenderState state) const
{
    auto iter = std::find(states_.begin(), states_.end(), state);
    return iter != states_.end();
}

const std::vector<DebugRenderer::RenderState>& DebugRenderer::GetStates() const
{
    return states_;
}

void DebugRenderer::clearDebugObjects()
{
    std::lock_guard<std::mutex> lk(debugObjectsMutex_);
    debugObjects_.clear();
}

void DebugRenderer::AddState(DebugRenderer::RenderState state)
{
    if (not IsStateEnabled(state))
    {
        states_.push_back(state);
    }
}

void DebugRenderer::RemoveState(DebugRenderer::RenderState state)
{
    auto iter = std::find(states_.begin(), states_.end(), state);

    if (iter != states_.end())
    {
        states_.erase(iter);
    }
}

void DebugRenderer::CreateDebugObjects()
{
    std::lock_guard<std::mutex> lk(debugObjectsMutex_);
    for (auto iter = toCreateDebugObjects_.begin(); iter != toCreateDebugObjects_.end();)
    {
        (*iter)->CreateBuffer();
        iter = toCreateDebugObjects_.erase(iter);
    }
}

void DebugRenderer::UpdateDebugObjectsIfNeeded()
{
    std::lock_guard<std::mutex> lk(debugObjectsMutex_);
    for (auto& debugObject : debugObjects_)
    {
        if (debugObject.toUpdate_)
            debugObject.UpdateBuffer();
    }
}

void DebugRenderer::RenderDebugObjects()
{
    std::lock_guard<std::mutex> lk(debugObjectsMutex_);
    for (const auto& debugObject : debugObjects_)
    {
        if (not debugObject.perObjectBufferId)
            continue;

        debugObject.BindBuffer();
        RenderModel(debugObject.model_);
    }
}

void DebugRenderer::LoadDefaultPerObjectBuffer()
{
}

void DebugRenderer::DrawGrid()
{
    if (gridShader_.IsReady() and gridPerObjectUpdateBufferId_)
    {
        gridShader_.Start();
        rendererContext_.graphicsApi_.BindShaderBuffer(*gridPerObjectUpdateBufferId_);
        rendererContext_.graphicsApi_.RenderQuad();
        gridShader_.Stop();
    }
}

void DebugRenderer::DrawDebugObjects()
{
    if (debugObjectShader_.IsReady())
    {
        CreateDebugObjects();
        UpdateDebugObjectsIfNeeded();

        debugObjectShader_.Start();
        RenderDebugObjects();
        debugObjectShader_.Stop();
    }
}

void DebugRenderer::DrawNormals()
{
    if (debugNormalShader_.IsReady() and meshDebugPerObjectBufferId_)
    {
        debugNormalShader_.Start();
        std::lock_guard<std::mutex> lk(meshInfoDebugObjectsMutex_);
        for (auto& [id, debugInfoMeshes] : meshDebugInfoSubscribers_)
        {
            for (auto& debugInfoMesh : debugInfoMeshes)
            {
                auto model = debugInfoMesh.modelWrapper.get().Get(LevelOfDetail::L1);
                if (model)
                {
                    for (auto& mesh : model->GetMeshes())
                    {
                        auto meshId = mesh.GetGraphicsObjectId();
                        if (meshId)
                        {
                            PerObjectUpdate update{rendererContext_.graphicsApi_.PrepareMatrixToLoad(
                                debugInfoMesh.gameObject.get().GetWorldTransform().CalculateCurrentMatrix() *
                                mesh.GetMeshTransform())};

                            rendererContext_.graphicsApi_.UpdateShaderBuffer(*meshDebugPerObjectBufferId_, &update);
                            rendererContext_.graphicsApi_.BindShaderBuffer(*meshDebugPerObjectBufferId_);
                            rendererContext_.graphicsApi_.RenderDebugNormals(*meshId);
                        }
                    }
                }
            }
        }
        debugNormalShader_.Stop();
    }
}

void DebugRenderer::RenderModel(const Model& model) const
{
    for (const auto& mesh : model.GetMeshes())
    {
        if (mesh.GetGraphicsObjectId())
        {
            BindMeshBuffers(mesh);
            rendererContext_.graphicsApi_.RenderMesh(*mesh.GetGraphicsObjectId());
        }
    }
}

void DebugRenderer::BindMeshBuffers(const Mesh& mesh) const
{
    const auto& perMeshObjectBuffer = mesh.GetMaterialShaderBufferId();
    if (perMeshObjectBuffer)
    {
        rendererContext_.graphicsApi_.BindShaderBuffer(*perMeshObjectBuffer);
    }
}
void DebugRenderer::RemoveTextureToRender(GraphicsApi::ID id)
{
    auto iter = std::find(texturesToRender.begin(), texturesToRender.end(), id);
    if (iter != texturesToRender.end())
    {
        texturesToRender.erase(iter);
    }
}
void DebugRenderer::AddTextureToRender(GraphicsApi::ID id)
{
    texturesToRender.push_back(id);
}
void DebugRenderer::cleanUp()
{
    physicsVisualizator_.Cleanup();
    navMeshVisualization_.Cleanup();
    boundingBoxVisualizator_.Cleanup();
    rayVisualizator_.Cleanup();
    selectionViewer_.Cleanup();
    brushVisualization_.Cleanup();

    debugObjectShader_.Clear();
    gridShader_.Clear();
    debugNormalShader_.Clear();
    textureShader_.Clear();

    if (gridPerObjectUpdateBufferId_)
    {
        rendererContext_.graphicsApi_.DeleteShaderBuffer(*gridPerObjectUpdateBufferId_);
        gridPerObjectUpdateBufferId_.reset();
    }

    if (texturePerObjectUpdateBufferId_)
    {
        rendererContext_.graphicsApi_.DeleteShaderBuffer(*texturePerObjectUpdateBufferId_);
        texturePerObjectUpdateBufferId_.reset();
    }

    if (textureColorBufferId_)
    {
        rendererContext_.graphicsApi_.DeleteShaderBuffer(*textureColorBufferId_);
        textureColorBufferId_.reset();
    }

    if (meshDebugPerObjectBufferId_)
    {
        rendererContext_.graphicsApi_.DeleteShaderBuffer(*meshDebugPerObjectBufferId_);
        meshDebugPerObjectBufferId_.reset();
    }
}
void DebugRenderer::ViewSelection(GameObject& gameObject)
{
    objectSelection = &gameObject;
    AddState(RenderState::ViewSelection);
}
void DebugRenderer::VisualizationBrush(const vec3& p, float r)
{
    brushRadius = r;
    brushPos    = p;
    AddState(RenderState::BrushVisualization);
}
void DebugRenderer::VisualizationNavMesh(const NavigationManager* nav)
{
    LOG_DEBUG << "IsNav=" << Utils::BoolToString(nav != nullptr);
    navigationManager = nav;
    AddState(RenderState::NavMesh);
}
}  // namespace GameEngine
