#pragma once
#include "Winmain.h"
#include "InputConfig.h"
#include <string>

class InputValidation;
class FadeManager;
class GameScene;
class TitleScene;

class OptionScene
{
public:
    OptionScene() = default;
    ~OptionScene();

    void Init(int currentSelectMode, bool currentShowFps);
    void Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight,
        FadeManager& fader, TitleScene& titleScene, int& ioSelectMode, bool& ioShowFps, bool& outGraphicChanged);
    void Draw(int screenWidth, int screenHeight, GameScene& gameScene, const TitleScene& titleScene,
        int selectMode, bool showFps) const;

private:
    enum class Page
    {
        Main,
        Controls
    };

    struct NavInput
    {
        bool up = false;
        bool down = false;
        bool left = false;
        bool right = false;
        bool confirm = false;
        bool back = false;
    };

    void UpdateMainPage(const InputValidation& input, const NavInput& nav, bool mouseMoved,
        int screenWidth, int screenHeight, FadeManager& fader,
        int& ioSelectMode, bool& ioShowFps, bool& outGraphicChanged);

    void UpdateControlsPage(const InputValidation& input, const NavInput& nav, bool mouseMoved,
        float deltaTime, int screenWidth, int screenHeight);

    void ExecuteControlSelection(const InputValidation& input);
    void SetStatus(const std::string& message, unsigned int color, float duration = 3.5f);

    void DrawMainPage(int screenWidth, int screenHeight, int selectMode, bool showFps) const;
    void DrawControlsPage(int screenWidth, int screenHeight) const;

    Page currentPage = Page::Main;
    int selectedIndex = 0; // Main: 0=画質, 1=FPS, 2=CONTROLS, 3=BACK

    // Controls: 0..8=アクション行, 9=FORMAT切替, 10=SAVE/LOAD/DEFAULT, 11=SAVE BOTH/BACK
    int controlRow = 0;
    int controlCol = 0;
    ConfigFormat currentFormat = ConfigFormat::Json;

    // リマッピング待機状態
    bool isRebinding = false;
    float rebindTimer = 0.0f;

    // ステータスメッセージ表示
    std::string statusMessage;
    unsigned int statusColor = 0;
    float statusTimer = 0.0f;

    // スティック・マウス移動の前フレーム状態
    bool prevStickUp = false;
    bool prevStickDown = false;
    bool prevStickLeft = false;
    bool prevStickRight = false;
    int prevMouseX = -1;
    int prevMouseY = -1;

    int headerFontHandle = -1;
    int itemFontHandle = -1;
    int smallFontHandle = -1;
};