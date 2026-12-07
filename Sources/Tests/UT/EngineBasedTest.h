#pragma once
#include <Containers/IdPool.h>
#include <Core/Diagnostics/MeasurementHandler.h>
#include <Logger/Log.h>
#include <Threading/ThreadSync.h>
#include <Time/TimerService.h>
#include <gtest/gtest.h>

#include <memory>

#include "Camera/ICamera.h"
#include "GameEngine/Components/ComponentContext.h"
#include "GameEngine/Components/ComponentFactory.h"
#include "GameEngine/Engine/EngineContext.h"
#include "GameEngine/Renderers/RenderersManager.h"
#include "GameEngine/Scene/Scene.hpp"
#include "Tests/Mocks/Api/GraphicsApiMock.h"
#include "Tests/Mocks/Api/InputManagerMock.h"
#include "Tests/Mocks/Api/WindowApiMock.hpp"
#include "Tests/Mocks/MockThreadSync.h"
#include "Tests/Mocks/Physics/FakePhysicsApi.h"
#include "Tests/Mocks/Physics/PhysicsApiMock.h"
#include "Tests/Mocks/Renderers/RendererFactoryMock.h"
#include "Tests/Mocks/Resources/ModelLoaderFactoryMock.h"
#include "Tests/Mocks/Resources/TextureLoaderMock.h"

using namespace GameEngine;
using namespace GameEngine::Components;

class EngineBasedTest : public ::testing::Test
{
public:
    EngineBasedTest(bool useFakePhysics = false);
    virtual ~EngineBasedTest();

    void SetUp() override;
    void TearDown() override;

    using GraphicsApiMock = GraphicsApi::GraphicsApiMock;

    Utils::IdPool IdPool;
    testing::NiceMock<Input::InputManagerMock> inputManagerMock;
    std::unique_ptr<EngineContext> engineContext;
    std::vector<GraphicsApi::DisplayMode> displayModes;

    Utils::Thread::MockThreadSync* threadSync;
    GraphicsApiMock* graphicsApi;
    GraphicsApi::WindowApiMock windowApiMock;
    RendererFactoryMock* rendererFactory;

    LoaderMock* modelLoaderMock;
    TextureLoaderMock* textureLoader;
    Scene* scene;
    ICamera* camera;
    bool useFakePhysics = false;

    void Update(Core::Time::Delta);

    PhysicsApiMock* GetPhysicsApiMock() const;
    FakePhysicsApi* GetFakePhysicsApi() const;

private:
    PhysicsApiMock* physicsApi{nullptr};
    FakePhysicsApi* fakePhysicsApi{nullptr};
};
