#include "OptionScene.h"
#include "InputValidation.h"
#include "FadeManager.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>

namespace
{
    int CalcOptionPanelWidth(int screenWidth)
    {
        int target = static_cast<int>(screenWidth * 0.52f);
        target = (std::max)(target, 640);
        target = (std::min)(target, screenWidth - 120);
        return target;
    }
}

OptionScene::~OptionScene()
{
    if (headerFontHandle != -1) DeleteFontToHandle(headerFontHandle);
    if (itemFontHandle != -1)   DeleteFontToHandle(itemFontHandle);
}

void OptionScene::Init(int currentSelectMode, bool currentShowFps)
{
    selectedIndex = 0;
    SetMouseDispFlag(TRUE);

    if (headerFontHandle == -1)
    {
        headerFontHandle = CreateFontToHandle("Meiryo UI", 48, 5, DX_FONTTYPE_ANTIALIASING_EDGE_8X8);
    }
    if (itemFontHandle == -1)
    {
        itemFontHandle = CreateFontToHandle("Meiryo UI", 24, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
}

void OptionScene::Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight,
    FadeManager& fader, TitleScene& titleScene, int& ioSelectMode, bool& ioShowFps, bool& outGraphicChanged)
{
    // タイトル画面から引き続き背景カメラをゆっくり動かす
    titleScene.AdvanceCamera(deltaTime);

    if (fader.IsFading()) return;

    const int itemCount = 3;
    int panelW = CalcOptionPanelWidth(screenWidth);
    int rowH = 56;
    int startX = (screenWidth - panelW) / 2;
    int startY = screenHeight / 2 - 60;
    int spacing = 74;

    // マウスホバー判定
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
    static bool prevLeft = false;
    static bool prevRight = false;
    static bool prevEnter = false;
    static bool prevEsc = false;

    bool currUp = (CheckHitKey(KEY_INPUT_UP) == 1 || CheckHitKey(KEY_INPUT_W) == 1);
    bool currDown = (CheckHitKey(KEY_INPUT_DOWN) == 1 || CheckHitKey(KEY_INPUT_S) == 1);
    bool currLeft = (CheckHitKey(KEY_INPUT_LEFT) == 1 || CheckHitKey(KEY_INPUT_A) == 1);
    bool currRight = (CheckHitKey(KEY_INPUT_RIGHT) == 1 || CheckHitKey(KEY_INPUT_D) == 1);
    bool currEnter = (CheckHitKey(KEY_INPUT_RETURN) == 1 || CheckHitKey(KEY_INPUT_SPACE) == 1);
    bool currEsc = (CheckHitKey(KEY_INPUT_BACK) == 1);

    if (currUp && !prevUp)     selectedIndex = (selectedIndex - 1 + itemCount) % itemCount;
    if (currDown && !prevDown) selectedIndex = (selectedIndex + 1) % itemCount;

    bool toggleTrigger = (currLeft && !prevLeft) || (currRight && !prevRight) ||
        (currEnter && !prevEnter) || (isMouseOver && input.IsMouseTrigger(InputValidation::Mouse::Left));

    if (toggleTrigger)
    {
        if (selectedIndex == 0)
        {
            // 画質切り替え (0: LOW <-> 1: HIGH)
            ioSelectMode = (ioSelectMode == 1) ? 0 : 1;
            outGraphicChanged = true;
        }
        else if (selectedIndex == 1)
        {
            // FPS表示切り替え
            ioShowFps = !ioShowFps;
        }
        else if (selectedIndex == 2)
        {
            fader.StartTransition(ModeState::TitleMode, 0.35f);
        }
    }

    if (currEsc && !prevEsc)
    {
        fader.StartTransition(ModeState::TitleMode, 0.35f);
    }

    prevUp = currUp;
    prevDown = currDown;
    prevLeft = currLeft;
    prevRight = currRight;
    prevEnter = currEnter;
    prevEsc = currEsc;
}

void OptionScene::Draw(int screenWidth, int screenHeight, GameScene& gameScene, const TitleScene& titleScene,
    int selectMode, bool showFps) const
{
    // 背景3Dフィールド描画
    float angle = titleScene.GetCameraAngle();
    float camRadius = 85.0f;
    SetCameraNearFar(1.0f, 3000.0f);
    SetCameraPositionAndTarget_UpVecY(
        VGet(sinf(angle) * camRadius, 45.0f + sinf(angle * 2.0f) * 4.0f, cosf(angle) * camRadius),
        VGet(0.0f, 22.0f, 0.0f)
    );
    gameScene.DrawFieldOnly();

    // オプション用の半透明ダークオーバーレイ
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 145);
    DrawBox(0, 0, screenWidth, screenHeight, GetColor(10, 12, 18), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // 見出し
    const char* header = "OPTION";
    int headerW = (headerFontHandle != -1)
        ? GetDrawStringWidthToHandle(header, -1, headerFontHandle)
        : GetDrawStringWidth(header, -1);
    if (headerFontHandle != -1)
    {
        DrawStringToHandle((screenWidth - headerW) / 2, screenHeight / 4, header, GetColor(245, 245, 250), headerFontHandle);
    }
    else
    {
        DrawString((screenWidth - headerW) / 2, screenHeight / 4, header, GetColor(245, 245, 250));
    }

    int panelW = CalcOptionPanelWidth(screenWidth);
    int rowH = 56;]

    int startX = (screenWidth - panelW) / 2;
    int startY = screenHeight / 2 - 60;
    int spacing = 74;

    const char* itemNames[3] = {
        "GRAPHICS QUALITY",
        "FPS DISPLAY",
        "BACK TO TITLE"
    };

    const char* itemValues[3] = {
        (selectMode == 1) ? "< HIGH (Shadow / AA x8) >" : "< LOW (Fast / No Shadow) >",
        showFps ? "< ON >" : "< OFF >",
        ""
    };

    for (int i = 0; i < 3; ++i)
    {
        int x1 = startX;
        int y1 = startY + i * spacing;
        int x2 = x1 + panelW;
        int y2 = y1 + rowH;
        bool isSelected = (selectedIndex == i);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 210 : 140);
        DrawBox(x1, y1, x2, y2, isSelected ? GetColor(45, 50, 65) : GetColor(22, 24, 30), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        DrawBox(x1, y1, x2, y2, isSelected ? GetColor(255, 215, 80) : GetColor(110, 115, 125), FALSE);

        unsigned int textColor = isSelected ? GetColor(255, 225, 110) : GetColor(215, 220, 225);
        int fontSize = (itemFontHandle != -1) ? 24 : GetFontSize();
        int textY = y1 + (rowH - fontSize) / 2;

        if (i < 2)
        {
            int valW = (itemFontHandle != -1)
                ? GetDrawStringWidthToHandle(itemValues[i], -1, itemFontHandle)
                : GetDrawStringWidth(itemValues[i], -1);
            int labelX = x1 + 24;
            int valX = x2 - valW - 24;

            if (itemFontHandle != -1)
            {
                DrawStringToHandle(labelX, textY, itemNames[i], textColor, itemFontHandle);
                DrawStringToHandle(valX, textY, itemValues[i], textColor, itemFontHandle);
            }
            else
            {
                DrawString(labelX, textY, itemNames[i], textColor);
                DrawString(valX, textY, itemValues[i], textColor);
            }
        }
        else
        {
            int labelW = (itemFontHandle != -1)
                ? GetDrawStringWidthToHandle(itemNames[i], -1, itemFontHandle)
                : GetDrawStringWidth(itemNames[i], -1);
            int labelX = x1 + (panelW - labelW) / 2;

            if (itemFontHandle != -1)
            {
                DrawStringToHandle(labelX, textY, itemNames[i], textColor, itemFontHandle);
            }
            else
            {
                DrawString(labelX, textY, itemNames[i], textColor);
            }
        }
    }
}