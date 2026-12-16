#pragma once
#include "StageConfig.h"

class InputValidation;
class FadeManager;
class GameScene;
class TitleScene;
enum class ModeState;

class StageSelectScene
{
public:
    StageSelectScene() = default;
    ~StageSelectScene();

    void Init(StageID currentStage, bool unlockedExtraStage);
    void Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight,
        FadeManager& fader, TitleScene& titleScene, StageID& ioSelectedStage, bool& outStageChanged);
    void Draw(int screenWidth, int screenHeight, GameScene& gameScene, const TitleScene& titleScene,
        StageID selectedStage, bool unlockedExtraStage) const;

private:
    void EnsureFontsLoaded();
    void ReleaseFonts();

    int selectedIndex = 0; // 0: NORMAL STAGE, 1: EXTRA STAGE, 2: BACK TO TITLE
    int headerFontHandle = -1;
    int itemFontHandle = -1;
    int subFontHandle = -1;
};