#include "TitleScene.h"
#include "InputValidation.h"
#include "FadeManager.h"
#include "GameScene.h"
#include "DxLib.h"
#include <cmath>

TitleScene::~TitleScene()
{
    if (titleFontHandle != -1) DeleteFontToHandle(titleFontHandle);
    if (menuFontHandle != -1)  DeleteFontToHandle(menuFontHandle);
    if (subFontHandle != -1)   DeleteFontToHandle(subFontHandle);
}

void TitleScene::Init()
{
    selectedIndex = 0;
    SetMouseDispFlag(TRUE); // メニュー画面ではマウスカーソルを表示

    if (titleFontHandle == -1)
    {
        titleFontHandle = CreateFontToHandle("Meiryo UI", 64, 6, DX_FONTTYPE_ANTIALIASING_EDGE_8X8);
        menuFontHandle = CreateFontToHandle("Meiryo UI", 28, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
        subFontHandle = CreateFontToHandle("Meiryo UI", 18, 2, DX_FONTTYPE_ANTIALIASING);
    }
}

void TitleScene::AdvanceCamera(float deltaTime)
{
    // マインクラフトのホーム画面のようにゆっくりと視点を旋回させる
    cameraAngle += 0.12f * deltaTime;
    if (cameraAngle > DX_TWO_PI_F)
    {
        cameraAngle -= DX_TWO_PI_F;
    }
}

void TitleScene::Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight, FadeManager& fader)
{
    AdvanceCamera(deltaTime);

    // フェード中は操作を受け付けない
    if (fader.IsFading()) return;

    const int itemCount = 3;
    int btnWidth = 280;
    int btnHeight = 48;
    int startX = (screenWidth - btnWidth) / 2;
    int startY = screenHeight / 2 + 20;
    int spacing = 64;

    // 1. マウスホバー判定
    int mouseX = 0, mouseY = 0;
    GetMousePoint(&mouseX, &mouseY);
    bool isMouseOverButton = false;

    for (int i = 0; i < itemCount; ++i)
    {
        int bx1 = startX;
        int by1 = startY + i * spacing;
        int bx2 = bx1 + btnWidth;
        int by2 = by1 + btnHeight;

        if (mouseX >= bx1 && mouseX <= bx2 && mouseY >= by1 && mouseY <= by2)
        {
            selectedIndex = i;
            isMouseOverButton = true;
            break;
        }
    }

    // 2. キーボード上下操作（トリガー判定）
    static bool prevUp = false;
    static bool prevDown = false;
    static bool prevEnter = false;

    bool currUp = (input.IsButtonPressed(KEY_INPUT_UP) == 1 || input.IsButtonPressed(KEY_INPUT_W) == 1);
    bool currDown = (input.IsButtonPressed(KEY_INPUT_DOWN) == 1 || input.IsButtonPressed(KEY_INPUT_S) == 1);
    bool currEnter = (input.IsButtonPressed(KEY_INPUT_RETURN) == 1 || input.IsButtonPressed(KEY_INPUT_SPACE) == 1);

    if (currUp && !prevUp)
    {
        selectedIndex = (selectedIndex - 1 + itemCount) % itemCount;
    }
    if (currDown && !prevDown)
    {
        selectedIndex = (selectedIndex + 1) % itemCount;
    }

    bool enterTrigger = (currEnter && !prevEnter);
    prevUp = currUp;
    prevDown = currDown;
    prevEnter = currEnter;

    // 3. 決定入力（ボタン上での左クリック または Enterキー）
    bool clickTrigger = (isMouseOverButton && input.IsMouseTrigger(InputValidation::Mouse::Left));
    if (clickTrigger || enterTrigger)
    {
        if (selectedIndex == 0)
        {
            fader.StartTransition(ModeState::StageSelectMode, 0.45f);
        }
        else if (selectedIndex == 1)
        {
            fader.StartTransition(ModeState::OptionMode, 0.35f);
        }
        else if (selectedIndex == 2)
        {
            fader.StartTransition(ModeState::ExitMode, 0.4f);
        }
    }
}

void TitleScene::Draw(int screenWidth, int screenHeight, GameScene& gameScene) const
{
    // --- 1. 3Dフィールド背景の描画（ゆっくり旋回するカメラ） ---
    float camRadius = 85.0f;
    float camX = sinf(cameraAngle) * camRadius;
    float camZ = cosf(cameraAngle) * camRadius;
    float camY = 45.0f + sinf(cameraAngle * 2.0f) * 4.0f;

    SetCameraNearFar(1.0f, 3000.0f);
    SetCameraPositionAndTarget_UpVecY(VGet(camX, camY, camZ), VGet(0.0f, 22.0f, 0.0f));
    gameScene.DrawFieldOnly();

    // UIが見やすいよう画面全体に薄い暗幕フィルターをかける
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 70);
    DrawBox(0, 0, screenWidth, screenHeight, GetColor(10, 12, 18), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // --- 2. タイトルロゴ描画 ---
    const char* titleText = "2026年度3D試作";
    int titleW = GetDrawStringWidthToHandle(titleText, -1, titleFontHandle);
    int titleX = (screenWidth - titleW) / 2;
    int titleY = screenHeight / 4;

    DrawStringToHandle(titleX, titleY, titleText, GetColor(245, 245, 250), titleFontHandle, GetColor(20, 20, 30));

    // タイトル下の装飾ライン
    int lineHalfW = 220;
    DrawLine(screenWidth / 2 - lineHalfW, titleY + 78, screenWidth / 2 + lineHalfW, titleY + 78, GetColor(200, 180, 120));

    // --- 3. メニューボタン描画 (GAME START / OPTION / EXIT) ---
    const char* labels[3] = { "GAME START", "OPTION", "EXIT" };
    int btnWidth = 280;
    int btnHeight = 48;
    int startX = (screenWidth - btnWidth) / 2;
    int startY = screenHeight / 2 + 20;
    int spacing = 64;

    for (int i = 0; i < 3; ++i)
    {
        int bx1 = startX;
        int by1 = startY + i * spacing;
        int bx2 = bx1 + btnWidth;
        int by2 = by1 + btnHeight;
        bool isSelected = (selectedIndex == i);

        // ボタン背景パネル
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, isSelected ? 210 : 140);
        unsigned int bgColor = isSelected ? GetColor(45, 50, 65) : GetColor(20, 22, 28);
        DrawBox(bx1, by1, bx2, by2, bgColor, TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        // ボタン枠線と左端アクセントバー
        unsigned int borderColor = isSelected ? GetColor(255, 215, 80) : GetColor(120, 125, 135);
        DrawBox(bx1, by1, bx2, by2, borderColor, FALSE);
        if (isSelected)
        {
            DrawBox(bx1, by1, bx1 + 6, by2, GetColor(255, 215, 80), TRUE);
        }

        // ボタンテキスト（中央揃え）
        int textW = GetDrawStringWidthToHandle(labels[i], -1, menuFontHandle);
        int tx = bx1 + (btnWidth - textW) / 2;
        int ty = by1 + (btnHeight - 28) / 2;
        unsigned int textColor = isSelected ? GetColor(255, 225, 110) : GetColor(210, 215, 220);
        DrawStringToHandle(tx, ty, labels[i], textColor, menuFontHandle);
    }

    // 操作ガイド
    const char* guideText = "W / S / Mouse : Select    Enter / Click : Decide";
    int guideW = GetDrawStringWidthToHandle(guideText, -1, subFontHandle);
    DrawStringToHandle((screenWidth - guideW) / 2, screenHeight - 45, guideText, GetColor(180, 185, 195), subFontHandle);
}