#include "BaseComponent.h"

#include <Containers/Variant.h>
#include <GameEngine/Objects/GameObject.h>
#include <GameEngine/Renderers/RendererFactory.h>
#include <Logger/Log.h>
#include <gmock/gmock.h>

#include <GameEngine/Scene/Scene.hpp>
#include <memory>

#include "Renderers/GUI/Manager.h"
#include "Scene/Navigation/NavigationManager.h"
#include "Tests/Mocks/Scene/SceneFactoryMock.h"

using namespace testing;

static EngineContext CreateEngineContext(GraphicsApi::WindowApiMock& windowApiMock, Input::InputManagerMock& inputManagerMock)
{
    auto graphicsApi = std::make_unique<::testing::NiceMock<GraphicsApi::GraphicsApiMock>>();

    ON_CALL(*graphicsApi, GetWindowApi()).WillByDefault(ReturnRef(windowApiMock));
    static std::vector<GraphicsApi::DisplayMode> displayModes;
    EXPECT_CALL(windowApiMock, GetDisplayModes()).WillRepeatedly(ReturnRef(displayModes));
    EXPECT_CALL(windowApiMock, GetInputManager()).WillRepeatedly(ReturnRef(inputManagerMock));

    return EngineContext{std::move(graphicsApi), std::make_unique<::testing::NiceMock<PhysicsApiMock>>(),
                         std::make_unique<SceneFactoryMock>()};
}

BaseComponentTestSchould::BaseComponentTestSchould()
    : windowApiMock_()
    , engineContext{CreateEngineContext(windowApiMock_, inputManagerMock_)}
    , graphicsApiMock_(dynamic_cast<::testing::NiceMock<GraphicsApi::GraphicsApiMock>&>(engineContext.GetGraphicsApi()))
    , physicsApiMock_(dynamic_cast<::testing::NiceMock<PhysicsApiMock>&>(engineContext.GetPhysicsApi()))
    , addEngineEvent([this](const auto& e) { onEngineEvent(e); })
    , navigationManager(physicsApiMock_)
    , guiManager_{std::make_unique<GUI::Manager>(inputManagerMock_)}
    , threadSync_(measurementHandler_)
    , renderersManager_(graphicsApiMock_, physicsApiMock_, gpuResourceLoader_, measurementHandler_, threadSync_, time_,
                        std::make_unique<RendererFactory>(graphicsApiMock_))
    , dialogueManager_(audioManager_, timerService_, inputManagerMock_, guiElementFactory_, *guiManager_, gameState_,
                       tweenManager, gameplayEvents, addEngineEvent)
    , scene("TestScene")
    , context_{scene,           sceneManager,      graphicsApiMock_,     gpuResourceLoader_, time_,        inputManagerMock_,
               physicsApiMock_, resourcesManager_, componentController_, renderersManager_,  *guiManager_, guiElementFactory_,
               timerService_,   dialogueManager_,  tweenManager,         audioManager_,      gameState_,   navigationManager,
               factionManager_}
    , componentFactory_(context_)

{
    ON_CALL(graphicsApiMock_, GetWindowApi()).WillByDefault(ReturnRef(windowApiMock_));
    EXPECT_CALL(frameBufferMock_, Init()).WillRepeatedly(Return(false));

    EXPECT_CALL(graphicsApiMock_, GetSupportedRenderers())
        .WillOnce(Return(std::vector<GraphicsApi::RendererType>{GraphicsApi::RendererType::SIMPLE}));
    EXPECT_CALL(graphicsApiMock_, CreateFrameBuffer(_)).WillRepeatedly(ReturnRef(frameBufferMock_));
    renderersManager_.Init();
    scene.InitResources(engineContext);

    obj_ = std::make_unique<GameEngine::GameObject>("Test GameObject", componentController_, componentFactory_, gameObjectIdPool);
}

BaseComponentTestSchould::~BaseComponentTestSchould()
{
    LOG_DEBUG << "";
}
void BaseComponentTestSchould::onEngineEvent(const EngineEvent& event)
{
    std::visit(visitor{[&](const SetGameStateFlag& e) { gameState_.setFlag(e.flag, e.value); }, [&](const SceneStartedEvent&) {},
                       [&](const QuitEvent&) {}, [&](const ChangeSceneEvent&) {}, [&](const ChangeSceneConfirmEvent&) {}},
               event);
}
