#pragma once
#include "Winmain.h"

class InputValidation;
class FadeManager;
class GameScene;

class TitleScene
{
public:
    TitleScene() = default;
    ~TitleScene();

    void Init();
    void Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight, FadeManager& fader);
    void Draw(int screenWidth, int screenHeight, GameScene& gameScene) const;

    // OptionSceneとカメラ角度を共有して背景の動きをシームレスにする用
    float GetCameraAngle() const { return cameraAngle; }
    void AdvanceCamera(float deltaTime);

private:
    int selectedIndex = 0; // 0: GAME START, 1: OPTION, 2: EXIT
    float cameraAngle = 0.0f;

    int titleFontHandle = -1;
    int menuFontHandle = -1;
    int subFontHandle = -1;
};