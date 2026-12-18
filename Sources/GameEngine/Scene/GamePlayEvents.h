#pragma once
#include <variant>

namespace GameEngine
{
class GameObject;

namespace Dialog
{
enum class Status
{
    Succeed,
    Failure
};

struct Started
{
};
struct Finished
{
    Status status{Status::Succeed};
};
}  // namespace Dialog

using GamePlayEvent = std::variant<Dialog::Started, Dialog::Finished>;
}  // namespace GameEngine
