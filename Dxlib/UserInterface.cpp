#include "UserInterface.h"
#include "GameContext.h"
#include "Character.h"
#include "Villain.h"
#include "Player.h"
#include <algorithm>
#include <cstdio>

GameUI::~GameUI()
{
    ReleaseFonts();
}

void GameUI::EnsureFontsLoaded()
{
    if (headerFontHandle == -1)
    {
        headerFontHandle = CreateFontToHandle("Meiryo UI", 28, 4, DX_FONTTYPE_ANTIALIASING_EDGE_4X4);
    }
    if (itemFontHandle == -1)
    {
        itemFontHandle = CreateFontToHandle("Meiryo UI", 20, 3, DX_FONTTYPE_ANTIALIASING);
    }
}

void GameUI::ReleaseFonts()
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
}

void GameUI::Init()
{
    EnsureFontsLoaded();
}

void GameUI::Draw(const GameContext& context, bool isBossBattle)
{
    EnsureFontsLoaded();

    int screenWidth = 1920;
    int screenHeight = 1080;
    GetScreenState(&screenWidth, &screenHeight, NULL);

    // 1. プレイヤーの体力 (画面左上)
    if (context.player)
    {
        float currentHp = context.player->GetHP();
        float maxHp = context.player->GetMaxHP();
        int level = context.player->GetLevel();

        DrawPlayerHP(currentHp, maxHp, level, 30, 30);
    }

    // 2. BOSSの体力 (画面中央下)
    if (isBossBattle && context.villain)
    {
        float bossHp = context.villain->GetHP();
        float bossMaxHp = context.villain->GetMaxHP();

        DrawBossHP(bossHp, bossMaxHp, "BOSS", screenWidth, screenHeight);
    }

    // 3. 非ボスキャラの体力 (ボス戦の有無にかかわらず各キャラの pos.y + 1.6 の位置に表示)
    if (context.enemies)
    {
        for (const auto& enemy : *context.enemies)
        {
            if (enemy && !enemy->GetIsBoss() && !enemy->GetIsDead())
            {
                DrawMobHP(*enemy, screenWidth, screenHeight);
            }
        }
    }
}
// プレイヤーの体力描画 (画面左上)
void GameUI::DrawPlayerHP(float currentHP, float maxHP, int level, int screenX, int screenY)
{
    float rate = std::clamp(currentHP / maxHP, 0.0f, 1.0f);

    // 半透明背景パネル
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);
    DrawBox(screenX - 10, screenY - 10, screenX + 280, screenY + 75, COLOR_BG_PANEL, TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // レベル表示 (例: Lv.1)
    char lvText[32];
    std::snprintf(lvText, sizeof(lvText), "Lv.%d", level);
    DrawStringToHandle(screenX, screenY, lvText, COLOR_WHITE, itemFontHandle);

    // 体力バー
    DrawGaugeBar(screenX, screenY + 28, 250, 18, rate, COLOR_PLAYER_HP);

    // 数値表示 (例: 100 / 100)
    char hpText[64];
    std::snprintf(hpText, sizeof(hpText), "%3.0f / %3.0f", currentHP, maxHP);
    int hpW = GetDrawStringWidthToHandle(hpText, -1, itemFontHandle);
    DrawStringToHandle(screenX + 250 - hpW, screenY + 50, hpText, COLOR_WHITE, itemFontHandle);
}

// BOSSの体力描画 (画面中央下)
void GameUI::DrawBossHP(float currentHP, float maxHP, const std::string& bossName, int screenWidth, int screenHeight)
{
    float rate = std::clamp(currentHP / maxHP, 0.0f, 1.0f);

    int barWidth = 700;
    int barHeight = 22;
    int posX = (screenWidth - barWidth) / 2;
    int posY = screenHeight - 80;

    // 半透明背景パネル
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);
    DrawBox(posX - 15, posY - 36, posX + barWidth + 15, posY + barHeight + 15, COLOR_BG_PANEL, TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // ボス名
    DrawStringToHandle(posX, posY - 32, bossName.c_str(), COLOR_WHITE, headerFontHandle, COLOR_BLACK);

    // 体力バー
    DrawGaugeBar(posX, posY, barWidth, barHeight, rate, COLOR_BOSS_HP);

    // パーセンテージ表示
    char pctText[32];
    std::snprintf(pctText, sizeof(pctText), "%.0f%%", rate * 100.0f);
    int pctW = GetDrawStringWidthToHandle(pctText, -1, itemFontHandle);
    DrawStringToHandle(posX + barWidth - pctW, posY - 26, pctText, COLOR_WHITE, itemFontHandle);
}


// -----------------------------------------------------------------------------
// 非ボスキャラの体力描画 (3D世界座標 pos.y + 1.6f から2D画面座標へ変換)
// -----------------------------------------------------------------------------
void GameUI::DrawMobHP(const Character& mob, int screenWidth, int screenHeight)
{
    VECTOR worldPos = mob.GetPos();
    worldPos.y += 16.0f;

    VECTOR screenPos = ConvWorldPosToScreenPos(worldPos);

    if (screenPos.z >= 0.0f && screenPos.z <= 1.0f)
    {
        float currentHP = mob.GetHP();
        float maxHP = (mob.GetMaxHP() > 0.0f) ? mob.GetMaxHP() : 100.0f;
        float rate = std::clamp(currentHP / maxHP, 0.0f, 1.0f);

        int barWidth = 80;
        int barHeight = 8;
        int posX = static_cast<int>(screenPos.x) - barWidth / 2;
        int posY = static_cast<int>(screenPos.y);

        if (posX + barWidth < 0 || posX > screenWidth || posY + barHeight < 0 || posY > screenHeight)
        {
            return;
        }

        DrawGaugeBar(posX, posY, barWidth, barHeight, rate, COLOR_MOB_HP);
    }
}

// -----------------------------------------------------------------------------
// ゲージバー描画共通関数
// -----------------------------------------------------------------------------
void GameUI::DrawGaugeBar(int x, int y, int width, int height, float rate, unsigned int fillColor, unsigned int bgColor)
{
    DrawBox(x, y, x + width, y + height, bgColor, TRUE);

    int fillWidth = static_cast<int>(width * rate);
    if (fillWidth > 0)
    {
        DrawBox(x, y, x + fillWidth, y + height, fillColor, TRUE);
    }

    DrawBox(x - 1, y - 1, x + width + 1, y + height + 1, COLOR_BLACK, FALSE);
    DrawBox(x, y, x + width, y + height, GetColor(200, 200, 200), FALSE);
}

