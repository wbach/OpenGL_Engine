#pragma once
#include <Serialization/TreeNode.h>

#include <functional>

#include "DialogEvents.h"
#include "GameEngine/Components/Controllers/CharacterController/CharacterControllerEvents.h"
#include "GameEngine/Scene/Scene.hpp"

namespace Utils::Time
{
class ITimerService;
}

namespace Input
{
class InputManager;
}

namespace GameEngine
{
namespace GUI
{
class Manager;
class Window;
class IElementFactory;
class VerticalLayout;
class MultiLineText;
class Text;
}  // namespace GUI

class IAudioManager;
class GameState;
class ITweenManager;
class Scene;

struct DialogContext
{
    Core::Time::ITimerService& timerService;
    IAudioManager& audioManager;
    Input::InputManager& inputManager;
    GUI::IElementFactory& guiFactory;
    GUI::Manager& guiManager;
    GameState& gameState;
    ITweenManager& tweenManager;
    std::function<void(DialogEvent&&)> sendEvent;
    std::function<void(EngineEvent)> addEngineEvent;
    Core::EventQueue<GamePlayEvent>& gameplayEventQueue;

    struct GuiWindow
    {
        GUI::Window* window{nullptr};
        GUI::VerticalLayout* layout{nullptr};
    };

    GUI::Window* sentenceWindow{nullptr};
    GUI::Text* npcNameText{nullptr};
    GUI::MultiLineText* sentenceText{nullptr};

    GUI::Window* optionsWindow{nullptr};
    GUI::VerticalLayout* optionsLayout{nullptr};

    TreeNode optionsButtonTemplate;

    GameObject* currentObject{nullptr};
    Components::DialogueComponent* currentComponent{nullptr};
};
void setAnimation(GameObject&, StartDialogEvent::Role);
}  // namespace GameEngine
