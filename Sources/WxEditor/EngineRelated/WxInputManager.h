#pragma once
#include <Input/InputManager.h>

#include <array>

class wxMouseEvent;

namespace WxEditor
{
class WxInputManager : public Input::InputManager
{
public:
    using KeyBuffer       = std::array<bool, 1000>;
    using WrapPointerFunc = std::function<void(int, int)>;

    WxInputManager(const vec2i&, WrapPointerFunc);
    void OnMouseMove(wxMouseEvent&);

    bool GetKey(KeyCodes::Type) override;
    bool GetMouseKey(KeyCodes::Type) override;
    void SetReleativeMouseMode(bool) override;
    vec2i CalcualteMouseMove() override;
    vec2i GetPixelMousePosition() override;
    vec2 GetMousePosition() override;
    void SetKeyToBuffer(Input::KeyInteger, bool) override;
    void ClearKeyBuffer() override;
    void SetCursorPosition(int, int) override;
    void GetPressedKeys() override;
    void ShowCursor(bool) override;

    void SetWindowSize(const vec2i&);

protected:
    KeyCodes::Type ConvertCode(uint32) const override;
    bool IsKeyUpEventType(uint32) const override;
    bool IsKeyDownEventType(uint32) const override;

private:
    vec2i windowSize;
    WrapPointerFunc wrapPointer;
    vec2i lastMousePosition;
    vec2i lastMouseMove;
    KeyBuffer keyBuffer;
    bool isRelativeMouseMode;
};
}  // namespace WxEditor
