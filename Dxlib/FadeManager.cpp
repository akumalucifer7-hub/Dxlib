#include "FadeManager.h"
#include "DxLib.h"

void FadeManager::StartTransition(ModeState targetMode, float duration)
{
    // すでにフェード中の場合は重複して開始しない
    if (state != FadeState::None) return;

    nextMode = targetMode;
    float safeDuration = (duration > 0.01f) ? duration : 0.01f;
    fadeSpeed = 255.0f / safeDuration;
    alpha = 0.0f;
    state = FadeState::FadeOut;
}

bool FadeManager::Update(float deltaTime, ModeState& outTargetMode)
{
    if (state == FadeState::FadeOut)
    {
        alpha += fadeSpeed * deltaTime;
        if (alpha >= 255.0f)
        {
            alpha = 255.0f;
            state = FadeState::FadeIn;
            outTargetMode = nextMode;
			return true; // フェードアウト完了時に true を返す
        }
    }
    else if (state == FadeState::FadeIn)
    {
        alpha -= fadeSpeed * deltaTime;
        if (alpha <= 0.0f)
        {
            alpha = 0.0f;
            state = FadeState::None;
        }
    }

    return false;
}

void FadeManager::Draw(int screenWidth, int screenHeight) const
{
    if (alpha <= 0.0f) return;

    SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(alpha));
    DrawBox(0, 0, screenWidth, screenHeight, GetColor(0, 0, 0), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}