
#include <Core/Diagnostics/MeasurementHandler.h>
#include <GameEngine/Resources/Models/Model.h>
#include <Types.h>
#include <gtest/gtest.h>
#include <unistd.h>

#include <memory>
#include <mutex>
#include <optional>

#include "Camera/Frustrum.h"
#include "GameEngine/Components/Animation/Animator.h"
#include "GameEngine/Components/Physics/MeshShape.h"
#include "GameEngine/Components/Physics/Rigidbody.h"
#include "GameEngine/Components/Renderer/Entity/RendererComponent.hpp"
#include "GameEngine/Engine/EngineContext.h"
#include "GameEngine/Renderers/Objects/Entity/ConcreteEntityRenderer.h"
#include "GameEngine/Renderers/RendererContext.h"
#include "GameEngine/Resources/Models/Model.h"
#include "GameEngine/Scene/Scene.hpp"
#include "Logger/Log.h"
#include "Objects/GameObject.h"
#include "Renderers/BaseRenderer.h"
#include "Tests/Mocks/Resources/GpuResourceLoaderMock.h"
#include "Tests/UT/EngineBasedTest.h"
#include "gmock/gmock.h"

using namespace testing;
using namespace GraphicsApi;

namespace GameEngine
{
namespace UT
{
const mat4 INDENITY_MATRIX(1.f);
const vec3 MATERIAL_AMBIENT{0.f, 0.f, 1.f};
const vec3 MATERIAL_DIFFUSE{1.f, 0.f, 1.f};
const vec3 MATERIAL_SPECULAR{1.f, 1.f, 1.f};

class RendererContainer : public GameEngine::BaseRenderer
{
public:
    RendererContainer(RendererContext& context)
        : BaseRenderer(context)
        , sut_(context)
    {
    }
    void init() override
    {
        sut_.init();
    }
    void prepare() override
    {
        sut_.prepare();
    }
    void render() override
    {
        LOG_DEBUG << "Render";
        sut_.render();
    }
    void setViewPort() override
    {
    }
    void blendRender() override
    {
        sut_.blendRender();
    }
    void subscribe(GameObject& o) override
    {
        sut_.subscribe(o);
    }
    void unSubscribe(GameObject& o) override
    {
        sut_.unSubscribe(o);
    }
    void unSubscribe(const Components::IComponent& c) override
    {
        sut_.unSubscribe(c);
    }
    void unSubscribeAll() override
    {
        sut_.unSubscribeAll();
    }
    void reloadShaders() override
    {
        sut_.reloadShaders();
    }

    ConcreteEntityRenderer sut_;
};

struct EntityRendererShould : public EngineBasedTest
{
    void SetUp() override
    {
        EngineBasedTest::SetUp();

        EXPECT_CALL(*rendererFactory, create(_))
            .WillOnce(
                [&](RendererContext& ctx)
                {
                    rendererContext                    = &ctx;
                    auto concreteEntityRendererWrapper = std::make_unique<RendererContainer>(ctx);
                    return concreteEntityRendererWrapper;
                });

        engineContext->GetRenderersManager().Init();
        engineContext->GetThreadSync().Stop();

        ON_CALL(*graphicsApi, PrepareMatrixToLoad(_)).WillByDefault(Return(INDENITY_MATRIX));
        ON_CALL(*modelLoaderMock, CheckExtension(_)).WillByDefault(Return(true));
        ON_CALL(*modelLoaderMock, ParseFile(_)).WillByDefault(Return(true));
        ON_CALL(*modelLoaderMock, Create()).WillByDefault([&]() { return CreateModel(); });
    }

    void ExpectRender()
    {
        EXPECT_CALL(*graphicsApi, BindShaderBuffer(_)).Times(AtLeast(1));
        EXPECT_CALL(*graphicsApi, RenderMesh(_)).Times(AtLeast(1));
    }

    GameObject* AddGameObject(const std::string& name = "TestGameObject")
    {
        LOG_DEBUG << "AddGameObject start";

        auto entity = scene->CreateGameObject(name);
        entity->AddComponent<Components::RendererComponent>().AddModel("Meshes/sphere.obj");
        entity->AddComponent<Animator>();
        entity->AddComponent<MeshShape>();
        entity->AddComponent<Rigidbody>();
        auto entityPtr = entity.get();
        scene->AddGameObject(std::move(entity));

        LOG_DEBUG << "AddGameObject done";

        return entityPtr;
    }

    std::unique_ptr<Model> CreateModel()
    {
        LOG_DEBUG << "CreateModel start";
        auto model = std::make_unique<Model>(*graphicsApi);
        Mesh mesh(GraphicsApi::RenderType::TRIANGLES, *graphicsApi);

        Material m;
        m.baseColor = MATERIAL_DIFFUSE;
        mesh.SetMaterial(m);
        model->AddMesh(std::move(mesh));
        LOG_DEBUG << "CreateModel end";
        return model;
    }

    void LoadAllGpuTask()
    {
        LOG_DEBUG << "LoadAllGpuTask";
        auto& gpuLoader = engineContext->GetGpuResourceLoader();
        while (gpuLoader.CountObjectsInQueues() > 0)
        {
            LOG_DEBUG << "RuntimeGpuTasks";
            engineContext->GetGpuResourceLoader().RuntimeGpuTasks();
        }
        LOG_DEBUG << "LoadAllGpuTask end";
    }

    GameTimeContext time_;
    Frustrum frustrum;
    GpuResourceLoaderMock gpuResourceLoaderMock;

    mat4 transformToShader_;

    RendererContext* rendererContext;
};

TEST_F(EntityRendererShould, RenderSingleObject)
{
    scene->Start();
    auto go = AddGameObject();
    go->SetWorldPosition(vec3(10));
    scene->FullUpdate(Utils::Time::DeltaTime(
        static_cast<int64>(0.1f * Utils::Time::DeltaTime::NANOSECONDS_PER_SECOND)));  // Apply object addition etc
    EXPECT_CALL(*graphicsApi, CreateMesh(_, _)).WillRepeatedly(Return(GraphicsApi::ID(IdPool.getId())));
    LoadAllGpuTask();

    ExpectRender();

    LOG_DEBUG << "Render";
    engineContext->GetRenderersManager().renderScene(*scene);
    LOG_DEBUG << "Done";

    SUCCEED();
}

TEST_F(EntityRendererShould, ParallelAddRemove)
{
    scene->Start();
    auto oldVerbose                = ::testing::GMOCK_FLAG(verbose);
    ::testing::GMOCK_FLAG(verbose) = "error";

    AddGameObject();
    ON_CALL(*graphicsApi, CreateMesh(_, _)).WillByDefault(Return(GraphicsApi::ID(IdPool.getId())));
    LoadAllGpuTask();

    std::atomic<bool> addStop{false};
    std::atomic<bool> removeStop{false};

    std::mutex objectMutex;
    using CreatedObjectContainer = std::vector<std::pair<GameObject*, IdType>>;
    CreatedObjectContainer objects;

    auto popRandomItem = [](CreatedObjectContainer& vec) -> std::optional<std::pair<GameObject*, IdType>>
    {
        if (vec.empty())
            return std::nullopt;

        float r      = std::clamp(getRandomFloat(), 0.f, std::nextafter(1.f, 0.f));
        size_t index = static_cast<size_t>(r * vec.size());

        auto item = vec[index];
        vec.erase(vec.begin() + index);
        return item;
    };

    std::thread gpuThread(
        [&]()
        {
            while (!addStop or !removeStop)
            {
                LoadAllGpuTask();
                engineContext->GetRenderersManager().renderScene(*scene);

                LOG_DEBUG << "EnityRendererdMeshes " << rendererContext->measurmentHandler_.GetValue("EnityRendererdMeshes");
                std::this_thread::sleep_for(std::chrono::microseconds(50));
            }
        });

    std::thread addThread(
        [&]()
        {
            for (int i = 0; i < 100; ++i)
            {
                {
                    std::lock_guard<std::mutex> lk(objectMutex);
                    auto go = AddGameObject();
                    objects.push_back({go, go->GetId()});
                    LOG_DEBUG << "Add go: " << go->GetName() << " id=" << go->GetId();
                }

                std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int>(getRandomFloat() * 1000)));
            }
            addStop = true;
        });

    std::thread logicThread(
        [&]()
        {
            while (!addStop or !objects.empty())
            {
                std::optional<std::pair<GameObject*, IdType>> maybeGo;
                {
                    std::lock_guard<std::mutex> lk(objectMutex);
                    maybeGo = popRandomItem(objects);
                }

                if (maybeGo)
                {
                    LOG_DEBUG << "Remove go: id=" << maybeGo->second;
                    LOG_DEBUG << "Ptr is set id=" << maybeGo->second;
                    LOG_DEBUG << "Check id=" << maybeGo->first->GetId();

                    if (maybeGo->first)
                    {
                        scene->RemoveGameObject(*maybeGo->first);
                    }
                }
                scene->FullUpdate(
                    Utils::Time::DeltaTime(static_cast<int64>(0.1f * Utils::Time::DeltaTime::NANOSECONDS_PER_SECOND)));
                std::this_thread::sleep_for(std::chrono::microseconds(static_cast<int>(getRandomFloat() * 1000)));
            }
            removeStop = true;
        });

    addThread.join();
    logicThread.join();
    gpuThread.join();

    // Nie sprawdzamy ASSERT_EQ – crash = fail
    LOG_DEBUG << "TestDone";
    SUCCEED();

    ::testing::GMOCK_FLAG(verbose) = oldVerbose;
}
}  // namespace UT
}  // namespace GameEngine
