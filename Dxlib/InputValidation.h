#pragma once
#include "DxLib.h"
#include <array>

class InputValidation
{
public:
    enum class Mouse
    {
        None = 0,
        Left = MOUSE_INPUT_LEFT,
        Right = MOUSE_INPUT_RIGHT,
        Middle = MOUSE_INPUT_MIDDLE
    };

    // XInput のボタンとトリガー（LT/RT）を統一して扱う列挙型
    enum class GamepadInput
    {
        None = -1,
        DpadUp = 0,
        DpadDown,
        DpadLeft,
        DpadRight,
        Start,
        Back,
        LeftThumb,
        RightThumb,
        LeftShoulder,   // LB
        RightShoulder,  // RB
        A,
        B,
        X,
        Y,
        LeftTrigger,    // LT
        RightTrigger    // RT
    };

    static InputValidation& Instance()
    {
        static InputValidation instance;
        return instance;
    }

    void ValidateInputUpdate();

    // --- キーボード入力 ---
    bool IsKeyPressed(int keyCode) const;
    bool IsKeyTrigger(int keyCode) const;
    bool IsKeyReleased(int keyCode) const;
    bool FindTriggeredKey(int& outKeyCode) const; // リマッピング用

    // --- マウス入力 ---
    bool IsMousePressed(Mouse button) const;
    bool IsMouseTrigger(Mouse button) const;
    bool IsMouseReleased(Mouse button) const;
    bool FindTriggeredMouse(Mouse& outButton) const; // リマッピング用
    void GetMousePosition(int& x, int& y) const;

    // --- コントローラー入力 (XInput / 既存互換) ---
    bool IsControllerConnected() const { return isControllerConnected; }
    bool IsButtonPressed(int xinputButton) const;
    bool IsButtonTrigger(int xinputButton) const;
    bool IsButtonReleased(int xinputButton) const;

    // --- コントローラー入力 (LT/RT対応の統一API) ---
    bool IsGamepadPressed(GamepadInput input, unsigned char triggerThreshold = 128) const;
    bool IsGamepadTrigger(GamepadInput input, unsigned char triggerThreshold = 128) const;
    bool IsGamepadReleased(GamepadInput input, unsigned char triggerThreshold = 128) const;
    bool FindTriggeredGamepad(GamepadInput& outInput, unsigned char triggerThreshold = 128) const; // リマッピング用

    // スティック・トリガーのアナログ値取得
    void GetLeftStick(float& x, float& y, float deadzone = 0.2f) const;
    void GetRightStick(float& x, float& y, float deadzone = 0.2f) const;
    float GetLeftTrigger(float deadzone = 0.1f) const;
    float GetRightTrigger(float deadzone = 0.1f) const;

private:
    static int ToXInputButton(GamepadInput input);
    static void ApplyRadialDeadzone(short rawX, short rawY, float deadzone, float& outX, float& outY);

    std::array<char, 256> currentKeyStates{};
    std::array<char, 256> previousKeyStates{};

    int currentMouseState = 0;
    int previousMouseState = 0;
    int mouseX = 0;
    int mouseY = 0;

    XINPUT_STATE currentJoypadState{};
    XINPUT_STATE previousJoypadState{};
    bool isControllerConnected = false;
};