#pragma once
#include <Core/Time/Stopwatch.h>
#include <Types.h>

#include <memory>

#include "GameEngine/Renderers/GUI/Layer/Layer.h"

namespace Utils
{
class MeasurementHandler;
}

namespace GameEngine
{
namespace GUI
{
class IElementFactory;
class Window;
class Text;
class VerticalLayout;
class Manager;
}  // namespace GUI

class DebugOverlay
{
public:
    DebugOverlay(Utils::MeasurementHandler&, GUI::Manager&, GUI::IElementFactory&);
    ~DebugOverlay();
    void Update();

private:
    void AdjustSize(float);

private:
    Utils::MeasurementHandler& measurementHandler_;
    GUI::Manager& guiManager_;
    GUI::IElementFactory& guiFactory_;
    GUI::VerticalLayout* verticalLayout_;
    GUI::Window* rootWindow_;
    GUI::Layer* layer_;
    IdType isShowSub_;
    Core::Time::Stopwatch updateTimer;
};
}  // namespace GameEngine
