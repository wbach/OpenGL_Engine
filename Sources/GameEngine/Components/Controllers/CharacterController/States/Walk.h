#pragma once
#include <concepts>

namespace GameEngine::Components
{
struct Walk
{
};
template <typename T>
concept IsWalking = std::derived_from<T, Walk>;
}  // namespace GameEngine::Components
