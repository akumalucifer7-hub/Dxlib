#pragma once
#include "Winmain.h"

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
    int selectedIndex = 0; // 0: グラフィック品質, 1: FPS表示, 2: BACK
    int headerFontHandle = -1;
    int itemFontHandle = -1;
};