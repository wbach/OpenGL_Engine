#pragma once
#include <concepts>

namespace GameEngine::Components
{
struct Sprint
{
};

template <typename T>
concept IsSprinting = std::derived_from<T, Sprint>;
}  // namespace GameEngine::Components
