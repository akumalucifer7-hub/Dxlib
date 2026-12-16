#pragma once
#include "Winmain.h"
#include"GameScene.h"
class InputValidation;
class FadeManager;

class GameOverScene
{
public:
    GameOverScene() = default;
    ~GameOverScene();

    void Init();
    void Update(const InputValidation& input, int screenWidth, int screenHeight, FadeManager& fader);
    void Draw(int screenWidth, int screenHeight,  GameScene& gameScene) const;

private:
    int selectedIndex = 0; // 0: RETRY (GameMode), 1: TITLE (TitleMode)
    int titleFontHandle = -1;
    int menuFontHandle = -1;
};