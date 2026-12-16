#include "StageSelectScene.h"
#include "Winmain.h"
#include "InputValidation.h"
#include "FadeManager.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>

namespace
{
    int CalcStagePanelWidth(int screenWidth)
    {
        int target = static_cast<int>(screenWidth * 0.44f);
        target = (std::max)(target, 480);
        target = (std::min)(target, screenWidth - 120);
        return target;
    }
}

StageSelectScene::~StageSelectScene()
{
    ReleaseFonts();
}

void StageSelectScene::EnsureFontsLoaded()
{
    if (headerFontHandle == -1)
    {
        headerFontHandle = CreateFontToHandle("Meiryo UI", 48, 5, DX_FONTTYPE_ANTIALIASING_EDGE_8X8);
    }
    if (itemFontHandle == -1)
    {
        itemFontHandle = CreateFontToHandle("Meiryo UI", 26, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
    if (subFontHandle == -1)
    {
        subFontHandle = CreateFontToHandle("Meiryo UI", 18, 2, DX_FONTTYPE_ANTIALIASING);
    }
}

void StageSelectScene::ReleaseFonts()
{
    if (headerFontHandle != -1)
    {
        DeleteFontToHandle(headerFontHandle);
        headerFontHandle = -1;
    }
    if (itemFontHandle != -1)
    {
        DeleteFontToHandle(itemFontHandle);
        itemFontHandle = -1;
    }
    if (subFontHandle != -1)
    {
        DeleteFontToHandle(subFontHandle);
        subFontHandle = -1;
    }
}

void StageSelectScene::Init(StageID currentStage, bool unlockedExtraStage)
{
    EnsureFontsLoaded();
    SetMouseDispFlag(TRUE);

    if (currentStage == StageID::ExtraStage && unlockedExtraStage)
    {
        selectedIndex = 1;
    }
    else
    {
        selectedIndex = 0;
    }
}

void StageSelectScene::Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight,
    FadeManager& fader, TitleScene& titleScene, StageID& ioSelectedStage, bool& outStageChanged)
{
    // タイトルと同一の背景カメラ旋回
    titleScene.AdvanceCamera(deltaTime);

    if (fader.IsFading()) return;

    const int itemCount = 3;
    int panelW = CalcStagePanelWidth(screenWidth);
    int rowH = 54;
    int startX = (screenWidth - panelW) / 2;
    int startY = screenHeight / 2 - 40;
    int spacing = 72;

    int mouseX = 0, mouseY = 0;
    GetMousePoint(&mouseX, &mouseY);
    bool isMouseOver = false;

    for (int i = 0; i < itemCount; ++i)
    {
        int x1 = startX;
        int y1 = startY + i * spacing;
        if (mouseX >= x1 && mouseX <= x1 + panelW && mouseY >= y1 && mouseY <= y1 + rowH)
        {
            selectedIndex = i;
            isMouseOver = true;
            break;
        }
    }

    static bool prevUp = false;
    static bool prevDown = false;
    static bool prevEnter = false;
    static bool prevBack = false;

    bool currUp = (CheckHitKey(KEY_INPUT_UP) == 1 || CheckHitKey(KEY_INPUT_W) == 1);
    bool currDown = (CheckHitKey(KEY_INPUT_DOWN) == 1 || CheckHitKey(KEY_INPUT_S) == 1);
    bool currEnter = (CheckHitKey(KEY_INPUT_RETURN) == 1 || CheckHitKey(KEY_INPUT_SPACE) == 1);
    bool currBack = (CheckHitKey(KEY_INPUT_BACK) == 1);

    if (currUp && !prevUp)
    {
        selectedIndex = (selectedIndex - 1 + itemCount) % itemCount;
    }
    if (currDown && !prevDown)
    {
        selectedIndex = (selectedIndex + 1) % itemCount;
    }

    bool decideTrigger = (currEnter && !prevEnter) ||
        (isMouseOver && input.IsMouseTrigger(InputValidation::Mouse::Left));

    if (decideTrigger)
    {
        if (selectedIndex == 0)
        {
            if (ioSelectedStage != StageID::NormalStage)
            {
                ioSelectedStage = StageID::NormalStage;
                outStageChanged = true;
            }
            fader.StartTransition(ModeState::GameMode, 0.5f);
        }
        else if (selectedIndex == 1)
        {
            if (ioSelectedStage != StageID::ExtraStage)
            {
                ioSelectedStage = StageID::ExtraStage;
                outStageChanged = true;
            }
            fader.StartTransition(ModeState::GameMode, 0.5f);
        }
        else if (selectedIndex == 2)
        {
            fader.StartTransition(ModeState::TitleMode, 0.35f);
        }
    }

    if (currBack && !prevBack)
    {
        fader.StartTransition(ModeState::TitleMode, 0.35f);
    }

    prevUp = currUp;
    prevDown = currDown;
    prevEnter = currEnter;
    prevBack = currBack;
}

void StageSelectScene::Draw(int screenWidth, int screenHeight, GameScene& gameScene, const TitleScene& titleScene,
    StageID selectedStage, bool unlockedExtraStage) const
{
    // 1. タイトルと同一の3Dフィールド背景描画
    float angle = titleScene.GetCameraAngle();
    float camRadius = 85.0f;
    SetCameraNearFar(1.0f, 3000.0f);
    SetCameraPositionAndTarget_UpVecY(
        VGet(sinf(angle) * camRadius, 45.0f + sinf(angle * 2.0f) * 4.0f, cosf(angle) * camRadius),
        VGet(0.0f, 22.0f, 0.0f)
    );
    gameScene.DrawFieldOnly();

    // タイトル・オプションと同様の半透明オーバーレイ
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 110);
    DrawBox(0, 0, screenWidth, screenHeight, GetColor(10, 12, 18), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // 2. 見出し
    const char* header = "STAGE SELECT";
    int headerW = (headerFontHandle != -1)
        ? GetDrawStringWidthToHandle(header, -1, headerFontHandle)
        : GetDrawStringWidth(header, -1);
    int headerX = (screenWidth - headerW) / 2;
    int headerY = screenHeight / 4;

    if (headerFontHandle != -1)
    {
        DrawStringToHandle(headerX, headerY, header, GetColor(245, 245, 250), headerFontHandle, GetColor(20, 20, 30));
    }
    else
    {
        DrawString(headerX, headerY, header, GetColor(245, 245, 250));
    }

    // 3. ステージ選択肢描画
    int panelW = CalcStagePanelWidth(screenWidth);
    int rowH = 54;
    int startX = (screenWidth - panelW) / 2;
    int startY = screenHeight / 2 - 40;
    int spacing = 72;

    const char* labels[3] = {
        "STAGE 1 (NORMAL)",
        unlockedExtraStage ? "EXTRA STAGE" : "EXTRA STAGE (CLEAR TO UNLOCK)",
        "BACK TO TITLE"
    };

    for (int i = 0; i < 3; ++i)
    {
        int x1 = startX;
        int y1 = startY + i * spacing;
        int x2 = x1 + panelW;
        int y2 = y1 + rowH;
        bool isSelected = (selectedIndex == i);

        bool isCurrentStageBadge =
            (i == 0 && selectedStage == StageID::NormalStage) ||
            (i == 1 && selectedStage == StageID::ExtraStage);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 210 : 140);
        DrawBox(x1, y1, x2, y2, isSelected ? GetColor(45, 50, 65) : GetColor(22, 24, 30), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        unsigned int borderColor = isSelected
            ? GetColor(255, 215, 80)
            : (isCurrentStageBadge ? GetColor(160, 185, 220) : GetColor(110, 115, 125));
        DrawBox(x1, y1, x2, y2, borderColor, FALSE);

        if (isSelected)
        {
            DrawBox(x1, y1, x1 + 6, y2, GetColor(255, 215, 80), TRUE);
        }

        unsigned int textColor = isSelected ? GetColor(255, 225, 110) : GetColor(215, 220, 225);
        int fontSize = (itemFontHandle != -1) ? 26 : GetFontSize();
        int textY = y1 + (rowH - fontSize) / 2;

        int labelW = (itemFontHandle != -1)
            ? GetDrawStringWidthToHandle(labels[i], -1, itemFontHandle)
            : GetDrawStringWidth(labels[i], -1);
        int textX = x1 + (panelW - labelW) / 2;

        if (itemFontHandle != -1)
        {
            DrawStringToHandle(textX, textY, labels[i], textColor, itemFontHandle);
        }
        else
        {
            DrawString(textX, textY, labels[i], textColor);
        }
    }

    // 4. 操作ガイド
    const char* guideText = "W / S / Mouse : Select    Enter / Click : Start    BackSpace : Title";
    int guideW = (subFontHandle != -1)
        ? GetDrawStringWidthToHandle(guideText, -1, subFontHandle)
        : GetDrawStringWidth(guideText, -1);
    int guideX = (screenWidth - guideW) / 2;
    int guideY = screenHeight - 45;

    if (subFontHandle != -1)
    {
        DrawStringToHandle(guideX, guideY, guideText, GetColor(180, 185, 195), subFontHandle);
    }
    else
    {
        DrawString(guideX, guideY, guideText, GetColor(180, 185, 195));
    }
}