#pragma once
#include <concepts>

namespace GameEngine::Components
{
struct Run
{
};
template <typename T>
concept IsRunning = std::derived_from<T, Run>;
}  // namespace GameEngine::Components
