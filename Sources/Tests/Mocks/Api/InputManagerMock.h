#pragma once
#include <Input/InputManager.h>
#include <gmock/gmock.h>

namespace Input
{
class InputManagerMock : public InputManager
{
public:
    MOCK_METHOD(bool, GetKey, (KeyCodes::Type), (override));
    MOCK_METHOD(bool, GetMouseKey, (KeyCodes::Type), (override));
    MOCK_METHOD(void, SetReleativeMouseMode, (bool), (override));
    MOCK_METHOD(vec2i, CalcualteMouseMove, (), (override));
    MOCK_METHOD(vec2i, GetPixelMousePosition, (), (override));
    MOCK_METHOD(vec2, GetMousePosition, (), (override));

    MOCK_METHOD(void, SetCursorPosition, (int, int), (override));
    MOCK_METHOD(void, SetKeyToBuffer, (KeyInteger, bool), (override));
    MOCK_METHOD(void, ClearKeyBuffer, (), (override));
    MOCK_METHOD(void, GetPressedKeys, (), (override));
    MOCK_METHOD(void, ShowCursor, (bool), (override));

    MOCK_METHOD(KeyCodes::Type, ConvertCode, (uint32), (const, override));
    MOCK_METHOD(bool, IsKeyUpEventType, (uint32), (const, override));
    MOCK_METHOD(bool, IsKeyDownEventType, (uint32), (const, override));

    void ExecuteOnKeyDown(KeyCodes::Type key)
    {
        InputManager::ExecuteOnKeyDown(key);
    }

    void ExecuteOnKeyUp(KeyCodes::Type key)
    {
        InputManager::ExecuteOnKeyUp(key);
    }
};
}  // namespace Input
