#pragma once

namespace GameEngine
{
class Scene;
class GameObject;

namespace Components
{
class AIController;

namespace AI::Quests
{
struct Context
{
    GameObject& gameObject;
    Scene& currentScene;
    AIController& controller;
};
}  // namespace AI::Quests
}  // namespace Components
};  // namespace GameEngine
