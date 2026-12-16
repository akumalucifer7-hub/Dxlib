#include "GameOverScene.h"
#include "InputValidation.h"
#include "FadeManager.h"
#include "DxLib.h"
#include"GameScene.h"

GameOverScene::~GameOverScene()
{
    if (titleFontHandle != -1) DeleteFontToHandle(titleFontHandle);
    if (menuFontHandle != -1)  DeleteFontToHandle(menuFontHandle);
}

void GameOverScene::Init()
{
    selectedIndex = 0;
    SetMouseDispFlag(TRUE);

    if (titleFontHandle == -1)
    {
        titleFontHandle = CreateFontToHandle("Meiryo UI", 64, 6, DX_FONTTYPE_ANTIALIASING_EDGE_8X8);
        menuFontHandle = CreateFontToHandle("Meiryo UI", 28, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
}

void GameOverScene::Update(const InputValidation& input, int screenWidth, int screenHeight, FadeManager& fader)
{
    if (fader.IsFading()) return;

    const int itemCount = 2;
    int btnWidth = 260;
    int btnHeight = 48;
    int startX = (screenWidth - btnWidth) / 2;
    int startY = screenHeight / 2 + 20;
    int spacing = 68;

    // マウスホバー判定
    int mouseX = 0, mouseY = 0;
    GetMousePoint(&mouseX, &mouseY);
    bool isMouseOver = false;

    for (int i = 0; i < itemCount; ++i)
    {
        int x1 = startX;
        int y1 = startY + i * spacing;
        if (mouseX >= x1 && mouseX <= x1 + btnWidth && mouseY >= y1 && mouseY <= y1 + btnHeight)
        {
            selectedIndex = i;
            isMouseOver = true;
            break;
        }
    }

    static bool prevUp = false;
    static bool prevDown = false;
    static bool prevEnter = false;

    bool currUp = (CheckHitKey(KEY_INPUT_UP) == 1 || CheckHitKey(KEY_INPUT_W) == 1);
    bool currDown = (CheckHitKey(KEY_INPUT_DOWN) == 1 || CheckHitKey(KEY_INPUT_S) == 1);
    bool currEnter = (CheckHitKey(KEY_INPUT_RETURN) == 1 || CheckHitKey(KEY_INPUT_SPACE) == 1);

    if (currUp && !prevUp)     selectedIndex = (selectedIndex - 1 + itemCount) % itemCount;
    if (currDown && !prevDown) selectedIndex = (selectedIndex + 1) % itemCount;

    bool enterTrigger = (currEnter && !prevEnter);
    prevUp = currUp;
    prevDown = currDown;
    prevEnter = currEnter;

    if ((isMouseOver && input.IsMouseTrigger(InputValidation::Mouse::Left)) || enterTrigger)
    {
        if (selectedIndex == 0)
        {
            fader.StartTransition(ModeState::GameMode, 0.5f);
        }
        else
        {
            fader.StartTransition(ModeState::TitleMode, 0.5f);
        }
    }
}

void GameOverScene::Draw(int screenWidth, int screenHeight,  GameScene& gameScene) const
{
    gameScene.DrawFieldOnly(); // 背景の3Dフィールドを描画
    const char* header = "GAME OVER";
    int headerW = GetDrawStringWidthToHandle(header, -1, titleFontHandle);
    DrawStringToHandle((screenWidth - headerW) / 2, screenHeight / 4, header, GetColor(235, 60, 60), titleFontHandle, GetColor(40, 0, 0));

    const char* labels[2] = { "RETRY", "TITLE" };
    int btnWidth = 260;
    int btnHeight = 48;
    int startX = (screenWidth - btnWidth) / 2;
    int startY = screenHeight / 2 + 20;
    int spacing = 68;

    for (int i = 0; i < 2; ++i)
    {
        int x1 = startX;
        int y1 = startY + i * spacing;
        int x2 = x1 + btnWidth;
        int y2 = y1 + btnHeight;
        bool isSelected = (selectedIndex == i);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 210 : 140);
        DrawBox(x1, y1, x2, y2, isSelected ? GetColor(65, 30, 35) : GetColor(28, 18, 20), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        DrawBox(x1, y1, x2, y2, isSelected ? GetColor(255, 190, 80) : GetColor(130, 90, 95), FALSE);

        int textW = GetDrawStringWidthToHandle(labels[i], -1, menuFontHandle);
        int tx = x1 + (btnWidth - textW) / 2;
        int ty = y1 + (btnHeight - 28) / 2;
        DrawStringToHandle(tx, ty, labels[i], isSelected ? GetColor(255, 220, 110) : GetColor(210, 200, 200), menuFontHandle);
    }
}