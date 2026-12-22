#include "InputValidation.h"
#include <algorithm>
#include <cmath>

void InputValidation::ValidateInputUpdate()
{
    previousKeyStates = currentKeyStates;
    previousMouseState = currentMouseState;
    previousJoypadState = currentJoypadState;

    GetHitKeyStateAll(currentKeyStates.data());

    currentMouseState = GetMouseInput();
    GetMousePoint(&mouseX, &mouseY);

    // Xbox コントローラー (XInput)
    if (GetJoypadNum() > 0 && GetJoypadXInputState(DX_INPUT_PAD1, &currentJoypadState) == 0)
    {
        isControllerConnected = true;
    }
    else
    {
        isControllerConnected = false;
        currentJoypadState = XINPUT_STATE{};
    }
}

bool InputValidation::IsKeyPressed(int keyCode) const
{
    if (keyCode < 0 || keyCode >= static_cast<int>(currentKeyStates.size())) return false;
    return currentKeyStates[keyCode] != 0;
}

bool InputValidation::IsKeyTrigger(int keyCode) const
{
    if (keyCode < 0 || keyCode >= static_cast<int>(currentKeyStates.size())) return false;
    return currentKeyStates[keyCode] != 0 && previousKeyStates[keyCode] == 0;
}

bool InputValidation::IsKeyReleased(int keyCode) const
{
    if (keyCode < 0 || keyCode >= static_cast<int>(currentKeyStates.size())) return false;
    return currentKeyStates[keyCode] == 0 && previousKeyStates[keyCode] != 0;
}

bool InputValidation::FindTriggeredKey(int& outKeyCode) const
{
    for (int i = 0; i < static_cast<int>(currentKeyStates.size()); ++i)
    {
        if (currentKeyStates[i] != 0 && previousKeyStates[i] == 0)
        {
            outKeyCode = i;
            return true;
        }
    }
    return false;
}

bool InputValidation::IsMousePressed(Mouse button) const
{
    if (button == Mouse::None) return false;
    return (currentMouseState & static_cast<int>(button)) != 0;
}

bool InputValidation::IsMouseTrigger(Mouse button) const
{
    if (button == Mouse::None) return false;
    const int mask = static_cast<int>(button);
    return (currentMouseState & mask) != 0 && (previousMouseState & mask) == 0;
}

bool InputValidation::IsMouseReleased(Mouse button) const
{
    if (button == Mouse::None) return false;
    const int mask = static_cast<int>(button);
    return (currentMouseState & mask) == 0 && (previousMouseState & mask) != 0;
}

bool InputValidation::FindTriggeredMouse(Mouse& outButton) const
{
    static constexpr std::array<Mouse, 3> kButtons = {
        Mouse::Left, Mouse::Right, Mouse::Middle
    };
    for (Mouse btn : kButtons)
    {
        if (IsMouseTrigger(btn))
        {
            outButton = btn;
            return true;
        }
    }
    return false;
}

void InputValidation::GetMousePosition(int& x, int& y) const
{
    x = mouseX;
    y = mouseY;
}

bool InputValidation::IsButtonPressed(int xinputButton) const
{
    if (!isControllerConnected || xinputButton < 0 || xinputButton >= 16) return false;
    return currentJoypadState.Buttons[xinputButton] != 0;
}

bool InputValidation::IsButtonTrigger(int xinputButton) const
{
    if (!isControllerConnected || xinputButton < 0 || xinputButton >= 16) return false;
    return currentJoypadState.Buttons[xinputButton] != 0 && previousJoypadState.Buttons[xinputButton] == 0;
}

bool InputValidation::IsButtonReleased(int xinputButton) const
{
    if (!isControllerConnected || xinputButton < 0 || xinputButton >= 16) return false;
    return currentJoypadState.Buttons[xinputButton] == 0 && previousJoypadState.Buttons[xinputButton] != 0;
}

int InputValidation::ToXInputButton(GamepadInput input)
{
    switch (input)
    {
    case GamepadInput::DpadUp:        return XINPUT_BUTTON_DPAD_UP;
    case GamepadInput::DpadDown:      return XINPUT_BUTTON_DPAD_DOWN;
    case GamepadInput::DpadLeft:      return XINPUT_BUTTON_DPAD_LEFT;
    case GamepadInput::DpadRight:     return XINPUT_BUTTON_DPAD_RIGHT;
    case GamepadInput::Start:         return XINPUT_BUTTON_START;
    case GamepadInput::Back:          return XINPUT_BUTTON_BACK;
    case GamepadInput::LeftThumb:     return XINPUT_BUTTON_LEFT_THUMB;
    case GamepadInput::RightThumb:    return XINPUT_BUTTON_RIGHT_THUMB;
    case GamepadInput::LeftShoulder:  return XINPUT_BUTTON_LEFT_SHOULDER;
    case GamepadInput::RightShoulder: return XINPUT_BUTTON_RIGHT_SHOULDER;
    case GamepadInput::A:             return XINPUT_BUTTON_A;
    case GamepadInput::B:             return XINPUT_BUTTON_B;
    case GamepadInput::X:             return XINPUT_BUTTON_X;
    case GamepadInput::Y:             return XINPUT_BUTTON_Y;
    default:                          return -1;
    }
}

bool InputValidation::IsGamepadPressed(GamepadInput input, unsigned char triggerThreshold) const
{
    if (!isControllerConnected || input == GamepadInput::None) return false;

    if (input == GamepadInput::LeftTrigger)
        return currentJoypadState.LeftTrigger >= triggerThreshold;
    if (input == GamepadInput::RightTrigger)
        return currentJoypadState.RightTrigger >= triggerThreshold;

    return IsButtonPressed(ToXInputButton(input));
}

bool InputValidation::IsGamepadTrigger(GamepadInput input, unsigned char triggerThreshold) const
{
    if (!isControllerConnected || input == GamepadInput::None) return false;

    if (input == GamepadInput::LeftTrigger)
        return currentJoypadState.LeftTrigger >= triggerThreshold &&
        previousJoypadState.LeftTrigger < triggerThreshold;
    if (input == GamepadInput::RightTrigger)
        return currentJoypadState.RightTrigger >= triggerThreshold &&
        previousJoypadState.RightTrigger < triggerThreshold;

    return IsButtonTrigger(ToXInputButton(input));
}

bool InputValidation::IsGamepadReleased(GamepadInput input, unsigned char triggerThreshold) const
{
    if (!isControllerConnected || input == GamepadInput::None) return false;

    if (input == GamepadInput::LeftTrigger)
        return currentJoypadState.LeftTrigger < triggerThreshold &&
        previousJoypadState.LeftTrigger >= triggerThreshold;
    if (input == GamepadInput::RightTrigger)
        return currentJoypadState.RightTrigger < triggerThreshold &&
        previousJoypadState.RightTrigger >= triggerThreshold;

    return IsButtonReleased(ToXInputButton(input));
}

bool InputValidation::FindTriggeredGamepad(GamepadInput& outInput, unsigned char triggerThreshold) const
{
    if (!isControllerConnected) return false;

    static constexpr std::array<GamepadInput, 16> kInputs = {
        GamepadInput::DpadUp, GamepadInput::DpadDown, GamepadInput::DpadLeft, GamepadInput::DpadRight,
        GamepadInput::Start, GamepadInput::Back, GamepadInput::LeftThumb, GamepadInput::RightThumb,
        GamepadInput::LeftShoulder, GamepadInput::RightShoulder,
        GamepadInput::A, GamepadInput::B, GamepadInput::X, GamepadInput::Y,
        GamepadInput::LeftTrigger, GamepadInput::RightTrigger
    };

    for (GamepadInput candidate : kInputs)
    {
        if (IsGamepadTrigger(candidate, triggerThreshold))
        {
            outInput = candidate;
            return true;
        }
    }
    return false;
}

void InputValidation::ApplyRadialDeadzone(short rawX, short rawY, float deadzone, float& outX, float& outY)
{
    deadzone = (std::max)(0.0f, (std::min)(0.99f, deadzone));

    float nx = (std::max)(-1.0f, (std::min)(1.0f, static_cast<float>(rawX) / 32767.0f));
    float ny = (std::max)(-1.0f, (std::min)(1.0f, static_cast<float>(rawY) / 32767.0f));

    float mag = std::sqrt(nx * nx + ny * ny);
    if (mag < deadzone)
    {
        outX = 0.0f;
        outY = 0.0f;
        return;
    }

    float scale = (std::min)(1.0f, (mag - deadzone) / (1.0f - deadzone)) / mag;
    outX = nx * scale;
    outY = ny * scale;
}

void InputValidation::GetLeftStick(float& x, float& y, float deadzone) const
{
    if (!isControllerConnected) { x = 0.0f; y = 0.0f; return; }
    ApplyRadialDeadzone(currentJoypadState.ThumbLX, currentJoypadState.ThumbLY, deadzone, x, y);
}

void InputValidation::GetRightStick(float& x, float& y, float deadzone) const
{
    if (!isControllerConnected) { x = 0.0f; y = 0.0f; return; }
    ApplyRadialDeadzone(currentJoypadState.ThumbRX, currentJoypadState.ThumbRY, deadzone, x, y);
}

float InputValidation::GetLeftTrigger(float deadzone) const
{
    if (!isControllerConnected) return 0.0f;
    float value = static_cast<float>(currentJoypadState.LeftTrigger) / 255.0f;
    return (value < deadzone) ? 0.0f : value;
}

float InputValidation::GetRightTrigger(float deadzone) const
{
    if (!isControllerConnected) return 0.0f;
    float value = static_cast<float>(currentJoypadState.RightTrigger) / 255.0f;
    return (value < deadzone) ? 0.0f : value;
}