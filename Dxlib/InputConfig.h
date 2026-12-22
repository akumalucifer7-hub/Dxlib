#pragma once
#include "InputValidation.h"
#include <array>
#include <string>

enum class GameAction
{
    MoveForward = 0,
    MoveBackward,
    MoveLeft,
    MoveRight,
    Attack,
    Evade,
    Jump,
    Special,
    GunAttack,
    CameraUp,
    CameraDown,
    CameraLeft,
    CameraRight,
    Count
};

enum class ConfigFormat
{
    Json,
    Csv
};

struct ActionBinding
{
    int keyCode = -1;
    InputValidation::Mouse mouseButton = InputValidation::Mouse::None;
    InputValidation::GamepadInput gamepad = InputValidation::GamepadInput::None;
};

struct CameraSettings
{
    float mouseSensitivity = 0.002f; // マウス感度
    float stickSensitivity = 0.03f;  // Xbox右スティック感度
    float stickDeadzone = 0.2f;   // 右スティックのデッドゾーン
    float keySensitivity = 0.03f;  // キー/ボタンでのカメラ回転速度
    bool  invertX = false;  // 左右反転
    bool  invertY = false;  // 上下反転
};

class InputConfig
{
public:
    static InputConfig& Instance()
    {
        static InputConfig instance;
        return instance;
    }

    static const char* GetDefaultPath(ConfigFormat format);
    static const char* ActionToString(GameAction action);
    static const char* KeyCodeToString(int keyCode);
    static const char* MouseToString(InputValidation::Mouse button);
    static const char* GamepadToString(InputValidation::GamepadInput input);
    static bool IsSupportedKeyCode(int keyCode);

    void ResetToDefault();

    // 拡張子 (.json / .csv) で自動判別して保存・読み込み
    bool SaveToFile(const std::string& filePath);
    bool LoadFromFile(const std::string& filePath);
    bool SaveToJson(const std::string& filePath);
    bool LoadFromJson(const std::string& filePath);
    bool SaveToCsv(const std::string& filePath);
    bool LoadFromCsv(const std::string& filePath);
    bool LoadOrCreateDefault(const std::string& filePath);

    // アクション単位の入力判定
    bool IsActionPressed(GameAction action, const InputValidation& input) const;
    bool IsActionTrigger(GameAction action, const InputValidation& input) const;
    bool IsActionReleased(GameAction action, const InputValidation& input) const;

    // バインディング取得・変更
    const ActionBinding& GetBinding(GameAction action) const;
    void SetBinding(GameAction action, const ActionBinding& binding);
    void SetKeyBinding(GameAction action, int keyCode);
    void SetMouseBinding(GameAction action, InputValidation::Mouse button);
    void SetGamepadBinding(GameAction action, InputValidation::GamepadInput pad);

    // カメラ設定取得・変更
    const CameraSettings& GetCameraSettings() const { return cameraSettings; }
    void SetCameraSettings(const CameraSettings& settings) { cameraSettings = settings; }

    const std::string& GetLastError() const { return lastError; }

private:
    InputConfig();

    std::array<ActionBinding, static_cast<size_t>(GameAction::Count)> bindings{};
    CameraSettings cameraSettings{};
    std::string lastError;
};