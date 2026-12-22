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
    constexpr int kHeaderFontSize = 42;
    constexpr int kItemFontSize = 24;
    constexpr int kSmallFontSize = 16;

    constexpr int kActionCount = static_cast<int>(GameAction::Count); // 9
    constexpr int kFormatRow = kActionCount;                         // 9
    constexpr int kFileBtnRow = kActionCount + 1;                     // 10 (SAVE / LOAD / DEFAULT)
    constexpr int kFooterBtnRow = kActionCount + 2;                     // 11 (SAVE BOTH / BACK)
    constexpr int kTotalCtrlRows = kActionCount + 3;                     // 12

    int CalcOptionPanelWidth(int screenWidth)
    {
        int target = static_cast<int>(screenWidth * 0.52f);
        target = (std::max)(target, 640);
        target = (std::min)(target, screenWidth - 120);
        return target;
    }

    struct ControlsLayout
    {
        int panelX;
        int panelW;
        int headerY;
        int subY;
        int tableHeaderY;
        int tableHeaderH;
        int startY;
        int rowH;
        int rowPitch;
        int actionColW;
        int deviceColW;
        int statusY;
        int helpY;

        int GetRowY(int row) const { return startY + row * rowPitch; }

        void GetDeviceColX(int col, int& outX1, int& outX2) const
        {
            outX1 = panelX + actionColW + col * deviceColW;
            outX2 = (col == 2) ? (panelX + panelW) : (outX1 + deviceColW);
        }

        void GetTripleBtnX(int col, int& outX1, int& outX2) const
        {
            const int gap = 8;
            const int btnW = (panelW - gap * 2) / 3;
            outX1 = panelX + col * (btnW + gap);
            outX2 = (col == 2) ? (panelX + panelW) : (outX1 + btnW);
        }

        void GetDoubleBtnX(int col, int& outX1, int& outX2) const
        {
            const int gap = 10;
            const int btnW = (panelW - gap) / 2;
            outX1 = panelX + col * (btnW + gap);
            outX2 = (col == 1) ? (panelX + panelW) : (outX1 + btnW);
        }
    };

    ControlsLayout CalcControlsLayout(int screenWidth, int screenHeight)
    {
        ControlsLayout L{};
        int targetW = static_cast<int>(screenWidth * 0.78f);
        targetW = (std::max)(targetW, 760);
        targetW = (std::min)(targetW, screenWidth - 60);

        L.panelW = targetW;
        L.panelX = (screenWidth - L.panelW) / 2;
        L.headerY = (std::max)(14, screenHeight / 28);
        L.subY = L.headerY + 48;
        L.tableHeaderY = L.subY + 28;
        L.tableHeaderH = 28;
        L.startY = L.tableHeaderY + L.tableHeaderH + 6;

        int availableH = screenHeight - L.startY - 82;
        L.rowPitch = (std::max)(28, (std::min)(44, availableH / kTotalCtrlRows));
        L.rowH = L.rowPitch - 4;

        L.actionColW = static_cast<int>(L.panelW * 0.28f);
        L.deviceColW = (L.panelW - L.actionColW) / 3;

        L.statusY = L.startY + kTotalCtrlRows * L.rowPitch + 10;
        L.helpY = screenHeight - 32;
        return L;
    }

    bool IsPointInRect(int px, int py, int x1, int y1, int x2, int y2)
    {
        return px >= x1 && px <= x2 && py >= y1 && py <= y2;
    }

    void DrawTextHandleOrDefault(int x, int y, const char* text, unsigned int color, int fontHandle)
    {
        if (fontHandle != -1) DrawStringToHandle(x, y, text, color, fontHandle);
        else DrawString(x, y, text, color);
    }

    int GetTextWidth(const char* text, int fontHandle)
    {
        return (fontHandle != -1)
            ? GetDrawStringWidthToHandle(text, -1, fontHandle)
            : GetDrawStringWidth(text, -1);
    }

    void DrawCenteredText(int x1, int y1, int x2, int y2, const char* text, unsigned int color, int fontHandle, int fontHeight)
    {
        int w = GetTextWidth(text, fontHandle);
        int h = (fontHandle != -1) ? fontHeight : GetFontSize();
        DrawTextHandleOrDefault(x1 + (x2 - x1 - w) / 2, y1 + (y2 - y1 - h) / 2, text, color, fontHandle);
    }
}

OptionScene::~OptionScene()
{
    if (headerFontHandle != -1) DeleteFontToHandle(headerFontHandle);
    if (itemFontHandle != -1)   DeleteFontToHandle(itemFontHandle);
    if (smallFontHandle != -1)  DeleteFontToHandle(smallFontHandle);
}

void OptionScene::Init(int currentSelectMode, bool currentShowFps)
{
    currentPage = Page::Main;
    selectedIndex = 0;
    controlRow = 0;
    controlCol = 0;
    isRebinding = false;
    rebindTimer = 0.0f;
    statusMessage.clear();
    statusTimer = 0.0f;
    prevStickUp = prevStickDown = prevStickLeft = prevStickRight = false;
    prevMouseX = prevMouseY = -1;

    SetMouseDispFlag(TRUE);

    if (headerFontHandle == -1)
    {
        headerFontHandle = CreateFontToHandle("Meiryo UI", kHeaderFontSize, 5, DX_FONTTYPE_ANTIALIASING_EDGE_8X8);
    }
    if (itemFontHandle == -1)
    {
        itemFontHandle = CreateFontToHandle("Meiryo UI", kItemFontSize, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
    if (smallFontHandle == -1)
    {
        smallFontHandle = CreateFontToHandle("Meiryo UI", kSmallFontSize, 3, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
}

void OptionScene::SetStatus(const std::string& message, unsigned int color, float duration)
{
    statusMessage = message;
    statusColor = color;
    statusTimer = duration;
}

void OptionScene::Update(const InputValidation& input, float deltaTime, int screenWidth, int screenHeight,
    FadeManager& fader, TitleScene& titleScene, int& ioSelectMode, bool& ioShowFps, bool& outGraphicChanged)
{
    // タイトル画面から引き続き背景カメラをゆっくり動かす
    titleScene.AdvanceCamera(deltaTime);

    if (statusTimer > 0.0f)
    {
        statusTimer -= deltaTime;
        if (statusTimer <= 0.0f)
        {
            statusTimer = 0.0f;
            statusMessage.clear();
        }
    }

    // Xbox 左スティックのエッジ判定（常に前フレーム状態を更新）
    float lx = 0.0f, ly = 0.0f;
    input.GetLeftStick(lx, ly);
    const bool currStickUp = (ly > 0.5f);
    const bool currStickDown = (ly < -0.5f);
    const bool currStickLeft = (lx < -0.5f);
    const bool currStickRight = (lx > 0.5f);

    NavInput nav;
    nav.up = input.IsKeyTrigger(KEY_INPUT_UP) || input.IsKeyTrigger(KEY_INPUT_W) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::DpadUp) || (currStickUp && !prevStickUp);
    nav.down = input.IsKeyTrigger(KEY_INPUT_DOWN) || input.IsKeyTrigger(KEY_INPUT_S) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::DpadDown) || (currStickDown && !prevStickDown);
    nav.left = input.IsKeyTrigger(KEY_INPUT_LEFT) || input.IsKeyTrigger(KEY_INPUT_A) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::DpadLeft) || (currStickLeft && !prevStickLeft);
    nav.right = input.IsKeyTrigger(KEY_INPUT_RIGHT) || input.IsKeyTrigger(KEY_INPUT_D) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::DpadRight) || (currStickRight && !prevStickRight);
    nav.confirm = input.IsKeyTrigger(KEY_INPUT_RETURN) || input.IsKeyTrigger(KEY_INPUT_SPACE) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::A);
    nav.back = input.IsKeyTrigger(KEY_INPUT_ESCAPE) || input.IsKeyTrigger(KEY_INPUT_BACK) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::B);

    prevStickUp = currStickUp;
    prevStickDown = currStickDown;
    prevStickLeft = currStickLeft;
    prevStickRight = currStickRight;

    int mouseX = 0, mouseY = 0;
    input.GetMousePosition(mouseX, mouseY);
    const bool mouseMoved = (mouseX != prevMouseX || mouseY != prevMouseY);
    prevMouseX = mouseX;
    prevMouseY = mouseY;

    if (fader.IsFading()) return;

    if (currentPage == Page::Main)
    {
        UpdateMainPage(input, nav, mouseMoved, screenWidth, screenHeight, fader, ioSelectMode, ioShowFps, outGraphicChanged);
    }
    else
    {
        UpdateControlsPage(input, nav, mouseMoved, deltaTime, screenWidth, screenHeight);
    }
}

void OptionScene::UpdateMainPage(const InputValidation& input, const NavInput& nav, bool mouseMoved,
    int screenWidth, int screenHeight, FadeManager& fader,
    int& ioSelectMode, bool& ioShowFps, bool& outGraphicChanged)
{
    const int itemCount = 4;
    const int panelW = CalcOptionPanelWidth(screenWidth);
    const int rowH = 56;
    const int startX = (screenWidth - panelW) / 2;
    const int startY = screenHeight / 2 - 80;
    const int spacing = 72;

    int mouseX = 0, mouseY = 0;
    input.GetMousePosition(mouseX, mouseY);
    int hoveredIndex = -1;

    for (int i = 0; i < itemCount; ++i)
    {
        int y1 = startY + i * spacing;
        if (IsPointInRect(mouseX, mouseY, startX, y1, startX + panelW, y1 + rowH))
        {
            hoveredIndex = i;
            if (mouseMoved) selectedIndex = i;
            break;
        }
    }

    if (nav.up)   selectedIndex = (selectedIndex - 1 + itemCount) % itemCount;
    if (nav.down) selectedIndex = (selectedIndex + 1) % itemCount;

    const bool clickTrigger = (hoveredIndex != -1) && input.IsMouseTrigger(InputValidation::Mouse::Left);
    if (clickTrigger) selectedIndex = hoveredIndex;

    const bool toggleTrigger = nav.left || nav.right || nav.confirm || clickTrigger;
    const bool activateTrigger = nav.confirm || clickTrigger;

    if (selectedIndex == 0 && toggleTrigger)
    {
        ioSelectMode = (ioSelectMode == 1) ? 0 : 1;
        outGraphicChanged = true;
    }
    else if (selectedIndex == 1 && toggleTrigger)
    {
        ioShowFps = !ioShowFps;
    }
    else if (selectedIndex == 2 && activateTrigger)
    {
        currentPage = Page::Controls;
        controlRow = 0;
        controlCol = 0;
        isRebinding = false;
        statusMessage.clear();
        statusTimer = 0.0f;
        return;
    }
    else if ((selectedIndex == 3 && activateTrigger) || nav.back)
    {
        fader.StartTransition(ModeState::TitleMode, 0.35f);
    }
}

void OptionScene::UpdateControlsPage(const InputValidation& input, const NavInput& nav, bool mouseMoved,
    float deltaTime, int screenWidth, int screenHeight)
{
    auto& config = InputConfig::Instance();

    // --- 1. リマッピング入力待機モード ---
    if (isRebinding)
    {
        rebindTimer -= deltaTime;
        if (input.IsKeyTrigger(KEY_INPUT_ESCAPE) || rebindTimer <= 0.0f)
        {
            isRebinding = false;
            SetStatus("Rebind cancelled.", GetColor(200, 200, 210), 2.0f);
            return;
        }

        const GameAction action = static_cast<GameAction>(controlRow);

        // DELETE キーで未割当 (NONE) にクリア
        if (input.IsKeyTrigger(KEY_INPUT_DELETE))
        {
            if (controlCol == 0) config.SetKeyBinding(action, -1);
            else if (controlCol == 1) config.SetMouseBinding(action, InputValidation::Mouse::None);
            else config.SetGamepadBinding(action, InputValidation::GamepadInput::None);

            isRebinding = false;
            SetStatus(std::string("Cleared ") + InputConfig::ActionToString(action) + " binding.", GetColor(255, 220, 120), 2.5f);
            return;
        }

        if (controlCol == 0) // キーボード待機
        {
            int keyCode = -1;
            if (input.FindTriggeredKey(keyCode))
            {
                if (InputConfig::IsSupportedKeyCode(keyCode))
                {
                    config.SetKeyBinding(action, keyCode);
                    isRebinding = false;
                    SetStatus(std::string(InputConfig::ActionToString(action)) + " [KEY] -> " + InputConfig::KeyCodeToString(keyCode),
                        GetColor(120, 255, 140), 3.0f);
                }
                else
                {
                    SetStatus("Unsupported key (ESC: Cancel / DEL: Clear)", GetColor(255, 190, 90), 2.5f);
                }
            }
        }
        else if (controlCol == 1) // マウス待機
        {
            InputValidation::Mouse btn = InputValidation::Mouse::None;
            if (input.FindTriggeredMouse(btn))
            {
                config.SetMouseBinding(action, btn);
                isRebinding = false;
                SetStatus(std::string(InputConfig::ActionToString(action)) + " [MOUSE] -> " + InputConfig::MouseToString(btn),
                    GetColor(120, 255, 140), 3.0f);
            }
        }
        else // Xbox コントローラー待機（Bボタンも自由に割当可）
        {
            InputValidation::GamepadInput pad = InputValidation::GamepadInput::None;
            if (input.FindTriggeredGamepad(pad))
            {
                config.SetGamepadBinding(action, pad);
                isRebinding = false;
                SetStatus(std::string(InputConfig::ActionToString(action)) + " [PAD] -> " + InputConfig::GamepadToString(pad),
                    GetColor(120, 255, 140), 3.0f);
            }
        }
        return;
    }

    // --- 2. 通常ナビゲーション ---
    if (nav.back)
    {
        currentPage = Page::Main;
        return;
    }

    // TAB または LB / RB で JSON <-> CSV を素早く切り替え
    if (input.IsKeyTrigger(KEY_INPUT_TAB) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::LeftShoulder) ||
        input.IsGamepadTrigger(InputValidation::GamepadInput::RightShoulder))
    {
        currentFormat = (currentFormat == ConfigFormat::Json) ? ConfigFormat::Csv : ConfigFormat::Json;
        SetStatus(std::string("Format: ") + InputConfig::GetDefaultPath(currentFormat), GetColor(160, 220, 255), 2.0f);
    }

    // マウスホバー / クリック判定
    const ControlsLayout L = CalcControlsLayout(screenWidth, screenHeight);
    int mouseX = 0, mouseY = 0;
    input.GetMousePosition(mouseX, mouseY);
    bool isMouseOverItem = false;

    for (int r = 0; r < kTotalCtrlRows; ++r)
    {
        int y1 = L.GetRowY(r);
        int y2 = y1 + L.rowH;
        if (mouseY < y1 || mouseY > y2) continue;

        if (r < kActionCount)
        {
            for (int c = 0; c < 3; ++c)
            {
                int x1 = 0, x2 = 0;
                L.GetDeviceColX(c, x1, x2);
                if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2))
                {
                    if (mouseMoved) { controlRow = r; controlCol = c; }
                    isMouseOverItem = true;
                    break;
                }
            }
        }
        else if (r == kFormatRow)
        {
            if (IsPointInRect(mouseX, mouseY, L.panelX, y1, L.panelX + L.panelW, y2))
            {
                if (mouseMoved) { controlRow = r; controlCol = 0; }
                isMouseOverItem = true;
            }
        }
        else if (r == kFileBtnRow)
        {
            for (int c = 0; c < 3; ++c)
            {
                int x1 = 0, x2 = 0;
                L.GetTripleBtnX(c, x1, x2);
                if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2))
                {
                    if (mouseMoved) { controlRow = r; controlCol = c; }
                    isMouseOverItem = true;
                    break;
                }
            }
        }
        else if (r == kFooterBtnRow)
        {
            for (int c = 0; c < 2; ++c)
            {
                int x1 = 0, x2 = 0;
                L.GetDoubleBtnX(c, x1, x2);
                if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2))
                {
                    if (mouseMoved) { controlRow = r; controlCol = c; }
                    isMouseOverItem = true;
                    break;
                }
            }
        }
    }

    // 上下移動
    if (nav.up)   controlRow = (controlRow - 1 + kTotalCtrlRows) % kTotalCtrlRows;
    if (nav.down) controlRow = (controlRow + 1) % kTotalCtrlRows;

    if (controlRow == kFormatRow)
    {
        controlCol = 0;
        if (nav.left || nav.right)
        {
            currentFormat = (currentFormat == ConfigFormat::Json) ? ConfigFormat::Csv : ConfigFormat::Json;
        }
    }
    else if (controlRow == kFooterBtnRow)
    {
        controlCol = (std::min)(controlCol, 1);
        if (nav.left || nav.right) controlCol = 1 - controlCol;
    }
    else
    {
        if (nav.left)  controlCol = (controlCol + 2) % 3;
        if (nav.right) controlCol = (controlCol + 1) % 3;
    }

    // アクション行で DELETE を押したら即クリア
    if (controlRow < kActionCount && input.IsKeyTrigger(KEY_INPUT_DELETE))
    {
        const GameAction action = static_cast<GameAction>(controlRow);
        if (controlCol == 0) config.SetKeyBinding(action, -1);
        else if (controlCol == 1) config.SetMouseBinding(action, InputValidation::Mouse::None);
        else config.SetGamepadBinding(action, InputValidation::GamepadInput::None);
        SetStatus(std::string("Cleared ") + InputConfig::ActionToString(action) + " binding.", GetColor(255, 220, 120), 2.5f);
        return;
    }

    const bool clickTrigger = isMouseOverItem && input.IsMouseTrigger(InputValidation::Mouse::Left);
    if (clickTrigger)
    {
        // マウスクリック時はホバー先の行・列を確実に反映
        for (int r = 0; r < kTotalCtrlRows; ++r)
        {
            int y1 = L.GetRowY(r), y2 = y1 + L.rowH;
            if (mouseY < y1 || mouseY > y2) continue;

            if (r < kActionCount)
            {
                for (int c = 0; c < 3; ++c)
                {
                    int x1 = 0, x2 = 0; L.GetDeviceColX(c, x1, x2);
                    if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2)) { controlRow = r; controlCol = c; }
                }
            }
            else if (r == kFormatRow) { controlRow = r; controlCol = 0; }
            else if (r == kFileBtnRow)
            {
                for (int c = 0; c < 3; ++c)
                {
                    int x1 = 0, x2 = 0; L.GetTripleBtnX(c, x1, x2);
                    if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2)) { controlRow = r; controlCol = c; }
                }
            }
            else if (r == kFooterBtnRow)
            {
                for (int c = 0; c < 2; ++c)
                {
                    int x1 = 0, x2 = 0; L.GetDoubleBtnX(c, x1, x2);
                    if (IsPointInRect(mouseX, mouseY, x1, y1, x2, y2)) { controlRow = r; controlCol = c; }
                }
            }
        }
    }

    if (nav.confirm || clickTrigger)
    {
        ExecuteControlSelection(input);
    }
}

void OptionScene::ExecuteControlSelection(const InputValidation& input)
{
    auto& config = InputConfig::Instance();
    const std::string path = InputConfig::GetDefaultPath(currentFormat);

    if (controlRow < kActionCount)
    {
        // リマッピング待機モードへ入る
        isRebinding = true;
        rebindTimer = 5.0f;

        if (controlCol == 0)
            SetStatus("Press a key... (ESC: Cancel / DEL: Clear)", GetColor(120, 230, 255), 5.0f);
        else if (controlCol == 1)
            SetStatus("Click Left / Right / Middle... (ESC: Cancel / DEL: Clear)", GetColor(120, 230, 255), 5.0f);
        else if (input.IsControllerConnected())
            SetStatus("Press Xbox button or LT/RT... (ESC: Cancel / DEL: Clear)", GetColor(120, 230, 255), 5.0f);
        else
            SetStatus("Xbox pad not connected (ESC: Cancel / DEL: Clear)", GetColor(255, 190, 90), 5.0f);
    }
    else if (controlRow == kFormatRow)
    {
        currentFormat = (currentFormat == ConfigFormat::Json) ? ConfigFormat::Csv : ConfigFormat::Json;
        SetStatus(std::string("Format: ") + InputConfig::GetDefaultPath(currentFormat), GetColor(160, 220, 255), 2.0f);
    }
    else if (controlRow == kFileBtnRow)
    {
        if (controlCol == 0) // SAVE
        {
            if (config.SaveToFile(path))
                SetStatus("Saved: " + path, GetColor(120, 255, 140), 3.5f);
            else
                SetStatus("Save failed: " + config.GetLastError(), GetColor(255, 100, 100), 4.5f);
        }
        else if (controlCol == 1) // LOAD
        {
            if (config.LoadFromFile(path))
            {
                if (config.GetLastError().empty())
                    SetStatus("Loaded: " + path, GetColor(120, 255, 140), 3.5f);
                else
                    SetStatus("Loaded (warning): " + config.GetLastError(), GetColor(255, 220, 90), 5.0f);
            }
            else
            {
                SetStatus("Load failed: " + config.GetLastError(), GetColor(255, 100, 100), 4.5f);
            }
        }
        else // DEFAULT
        {
            config.ResetToDefault();
            SetStatus("Reset to default (Press SAVE to write file).", GetColor(255, 220, 120), 3.5f);
        }
    }
    else if (controlRow == kFooterBtnRow)
    {
        if (controlCol == 0) // SAVE BOTH
        {
            bool okJson = config.SaveToJson(InputConfig::GetDefaultPath(ConfigFormat::Json));
            bool okCsv = config.SaveToCsv(InputConfig::GetDefaultPath(ConfigFormat::Csv));
            if (okJson && okCsv)
                SetStatus("Saved both: controls.json & controls.csv", GetColor(120, 255, 140), 3.5f);
            else
                SetStatus("Save failed: " + config.GetLastError(), GetColor(255, 100, 100), 4.5f);
        }
        else // BACK TO OPTION
        {
            currentPage = Page::Main;
        }
    }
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
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, (currentPage == Page::Controls) ? 185 : 145);
    DrawBox(0, 0, screenWidth, screenHeight, GetColor(10, 12, 18), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    if (currentPage == Page::Main)
    {
        DrawMainPage(screenWidth, screenHeight, selectMode, showFps);
    }
    else
    {
        DrawControlsPage(screenWidth, screenHeight);
    }
}

void OptionScene::DrawMainPage(int screenWidth, int screenHeight, int selectMode, bool showFps) const
{
    const char* header = "OPTION";
    int headerW = GetTextWidth(header, headerFontHandle);
    DrawTextHandleOrDefault((screenWidth - headerW) / 2, screenHeight / 5, header, GetColor(245, 245, 250), headerFontHandle);

    const int panelW = CalcOptionPanelWidth(screenWidth);
    const int rowH = 56;
    const int startX = (screenWidth - panelW) / 2;
    const int startY = screenHeight / 2 - 80;
    const int spacing = 72;

    const char* itemNames[4] = {
        "GRAPHICS QUALITY",
        "FPS DISPLAY",
        "CONTROLS",
        "BACK TO TITLE"
    };

    const char* itemValues[4] = {
        (selectMode == 1) ? "< HIGH (Shadow / AA x8) >" : "< LOW (Fast / No Shadow) >",
        showFps ? "< ON >" : "< OFF >",
        "< KEY / MOUSE / XBOX PAD >",
        ""
    };

    for (int i = 0; i < 4; ++i)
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
        int fontSize = (itemFontHandle != -1) ? kItemFontSize : GetFontSize();
        int textY = y1 + (rowH - fontSize) / 2;

        if (i < 3)
        {
            int valW = GetTextWidth(itemValues[i], itemFontHandle);
            DrawTextHandleOrDefault(x1 + 24, textY, itemNames[i], textColor, itemFontHandle);
            DrawTextHandleOrDefault(x2 - valW - 24, textY, itemValues[i], textColor, itemFontHandle);
        }
        else
        {
            DrawCenteredText(x1, y1, x2, y2, itemNames[i], textColor, itemFontHandle, kItemFontSize);
        }
    }

    const char* help = "[Arrow/Stick] Select   [Enter/A/Click] Decide   [Esc/B] Back";
    int helpW = GetTextWidth(help, smallFontHandle);
    DrawTextHandleOrDefault((screenWidth - helpW) / 2, screenHeight - 38, help, GetColor(180, 185, 195), smallFontHandle);
}

void OptionScene::DrawControlsPage(int screenWidth, int screenHeight) const
{
    const ControlsLayout L = CalcControlsLayout(screenWidth, screenHeight);
    const auto& config = InputConfig::Instance();
    const bool padConnected = InputValidation::Instance().IsControllerConnected();
    const bool blinkOn = ((GetNowCount() / 220) % 2) == 0;

    // タイトル・サブタイトル
    const char* header = "CONTROLS";
    int headerW = GetTextWidth(header, headerFontHandle);
    DrawTextHandleOrDefault((screenWidth - headerW) / 2, L.headerY, header, GetColor(245, 245, 250), headerFontHandle);

    std::string subText = std::string("FILE: ") + InputConfig::GetDefaultPath(currentFormat) +
        (padConnected ? "   |   XBOX PAD: CONNECTED" : "   |   XBOX PAD: NOT CONNECTED");
    int subW = GetTextWidth(subText.c_str(), smallFontHandle);
    DrawTextHandleOrDefault((screenWidth - subW) / 2, L.subY, subText.c_str(),
        padConnected ? GetColor(140, 235, 160) : GetColor(180, 185, 195), smallFontHandle);

    // テーブル見出し
    const int hx1 = L.panelX;
    const int hx2 = L.panelX + L.panelW;
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 190);
    DrawBox(hx1, L.tableHeaderY, hx2, L.tableHeaderY + L.tableHeaderH, GetColor(30, 35, 48), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    DrawBox(hx1, L.tableHeaderY, hx2, L.tableHeaderY + L.tableHeaderH, GetColor(120, 130, 150), FALSE);

    const unsigned int headColor = GetColor(220, 225, 235);
    DrawCenteredText(hx1, L.tableHeaderY, hx1 + L.actionColW, L.tableHeaderY + L.tableHeaderH, "ACTION", headColor, smallFontHandle, kSmallFontSize);
    const char* colHeaders[3] = { "KEYBOARD", "MOUSE", "XBOX PAD" };
    for (int c = 0; c < 3; ++c)
    {
        int cx1 = 0, cx2 = 0;
        L.GetDeviceColX(c, cx1, cx2);
        DrawCenteredText(cx1, L.tableHeaderY, cx2, L.tableHeaderY + L.tableHeaderH, colHeaders[c], headColor, smallFontHandle, kSmallFontSize);
    }

    // 1. アクション行 (0..8)
    for (int r = 0; r < kActionCount; ++r)
    {
        const GameAction action = static_cast<GameAction>(r);
        const ActionBinding& b = config.GetBinding(action);
        const int y1 = L.GetRowY(r);
        const int y2 = y1 + L.rowH;
        const bool isRowActive = (controlRow == r);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, isRowActive ? 200 : 140);
        DrawBox(hx1, y1, hx1 + L.actionColW, y2, isRowActive ? GetColor(42, 48, 65) : GetColor(22, 24, 30), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        DrawBox(hx1, y1, hx1 + L.actionColW, y2, isRowActive ? GetColor(200, 175, 90) : GetColor(85, 90, 105), FALSE);

        int textY = y1 + (L.rowH - ((smallFontHandle != -1) ? kSmallFontSize : GetFontSize())) / 2;
        DrawTextHandleOrDefault(hx1 + 14, textY, InputConfig::ActionToString(action),
            isRowActive ? GetColor(255, 230, 130) : GetColor(215, 220, 225), smallFontHandle);

        const char* values[3] = {
            InputConfig::KeyCodeToString(b.keyCode),
            InputConfig::MouseToString(b.mouseButton),
            InputConfig::GamepadToString(b.gamepad)
        };

        for (int c = 0; c < 3; ++c)
        {
            int cx1 = 0, cx2 = 0;
            L.GetDeviceColX(c, cx1, cx2);
            const bool isCellSelected = (controlRow == r && controlCol == c);
            const bool isCellRebinding = (isCellSelected && isRebinding);

            unsigned int bgColor = isCellRebinding ? (blinkOn ? GetColor(115, 55, 35) : GetColor(75, 35, 25))
                : (isCellSelected ? GetColor(55, 62, 82) : GetColor(24, 27, 34));
            unsigned int borderColor = isCellRebinding ? GetColor(255, 135, 80)
                : (isCellSelected ? GetColor(255, 215, 80) : GetColor(85, 90, 105));
            unsigned int txtColor = isCellRebinding ? GetColor(255, 235, 190)
                : (isCellSelected ? GetColor(255, 230, 120) : GetColor(210, 215, 225));

            SetDrawBlendMode(DX_BLENDMODE_ALPHA, isCellSelected ? 225 : 150);
            DrawBox(cx1, y1, cx2, y2, bgColor, TRUE);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            DrawBox(cx1, y1, cx2, y2, borderColor, FALSE);

            const char* label = isCellRebinding
                ? (c == 0 ? "[ PRESS KEY ]" : (c == 1 ? "[ CLICK ]" : "[ PRESS PAD ]"))
                : values[c];
            DrawCenteredText(cx1, y1, cx2, y2, label, txtColor, smallFontHandle, kSmallFontSize);
        }
    }

    // 2. FORMAT 切替行 (row 9)
    {
        const int y1 = L.GetRowY(kFormatRow);
        const int y2 = y1 + L.rowH;
        const bool sel = (controlRow == kFormatRow);
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, sel ? 215 : 145);
        DrawBox(hx1, y1, hx2, y2, sel ? GetColor(45, 52, 70) : GetColor(22, 24, 30), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        DrawBox(hx1, y1, hx2, y2, sel ? GetColor(255, 215, 80) : GetColor(100, 108, 120), FALSE);

        const char* val = (currentFormat == ConfigFormat::Json)
            ? "< JSON (controls.json) >"
            : "< CSV (controls.csv) >";
        unsigned int col = sel ? GetColor(255, 225, 110) : GetColor(215, 220, 225);
        int textY = y1 + (L.rowH - ((smallFontHandle != -1) ? kSmallFontSize : GetFontSize())) / 2;
        DrawTextHandleOrDefault(hx1 + 14, textY, "FILE FORMAT", col, smallFontHandle);
        DrawTextHandleOrDefault(hx2 - GetTextWidth(val, smallFontHandle) - 18, textY, val, col, smallFontHandle);
    }

    // 3. SAVE / LOAD / DEFAULT ボタン行 (row 10)
    const char* fileLabels[3] = { "SAVE FILE", "LOAD FILE", "RESET DEFAULT" };
    for (int c = 0; c < 3; ++c)
    {
        int x1 = 0, x2 = 0;
        L.GetTripleBtnX(c, x1, x2);
        const int y1 = L.GetRowY(kFileBtnRow);
        const int y2 = y1 + L.rowH;
        const bool sel = (controlRow == kFileBtnRow && controlCol == c);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, sel ? 225 : 150);
        DrawBox(x1, y1, x2, y2, sel ? GetColor(50, 68, 80) : GetColor(26, 30, 38), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        DrawBox(x1, y1, x2, y2, sel ? GetColor(255, 215, 80) : GetColor(105, 112, 125), FALSE);

        DrawCenteredText(x1, y1, x2, y2, fileLabels[c],
            sel ? GetColor(255, 230, 120) : GetColor(215, 220, 225), smallFontHandle, kSmallFontSize);
    }

    // 4. SAVE JSON & CSV / BACK ボタン行 (row 11)
    const char* footerLabels[2] = { "SAVE BOTH (JSON + CSV)", "BACK TO OPTION" };
    for (int c = 0; c < 2; ++c)
    {
        int x1 = 0, x2 = 0;
        L.GetDoubleBtnX(c, x1, x2);
        const int y1 = L.GetRowY(kFooterBtnRow);
        const int y2 = y1 + L.rowH;
        const bool sel = (controlRow == kFooterBtnRow && controlCol == c);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, sel ? 225 : 150);
        DrawBox(x1, y1, x2, y2, sel ? GetColor(50, 56, 72) : GetColor(24, 26, 34), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        DrawBox(x1, y1, x2, y2, sel ? GetColor(255, 215, 80) : GetColor(105, 112, 125), FALSE);

        DrawCenteredText(x1, y1, x2, y2, footerLabels[c],
            sel ? GetColor(255, 230, 120) : GetColor(215, 220, 225), smallFontHandle, kSmallFontSize);
    }

    // ステータスメッセージ
    if (!statusMessage.empty())
    {
        int msgW = GetTextWidth(statusMessage.c_str(), smallFontHandle);
        DrawTextHandleOrDefault((screenWidth - msgW) / 2, L.statusY, statusMessage.c_str(), statusColor, smallFontHandle);
    }

    // 操作ガイド
    const char* help = "[Arrow/Stick] Move   [Enter/A/Click] Edit/Exec   [Del] Clear   [Tab/LB/RB] Format   [Esc/B] Back";
    int helpW = GetTextWidth(help, smallFontHandle);
    DrawTextHandleOrDefault((screenWidth - helpW) / 2, L.helpY, help, GetColor(180, 185, 195), smallFontHandle);
}