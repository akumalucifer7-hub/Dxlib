#pragma once
#include "Winmain.h"

class FadeManager
{
public:
    enum class FadeState
    {
        None,
        FadeOut,
        FadeIn
    };

    FadeManager() = default;

    // 指定したシーンへのフェード遷移を開始する
    void StartTransition(ModeState targetMode, float duration = 0.45f);

    // 更新処理：フェードアウトが完了して画面が真っ暗になった瞬間のフレームのみ true を返す
    bool Update(float deltaTime, ModeState& outTargetMode);

    // 黒幕の描画
    void Draw(int screenWidth, int screenHeight) const;

    // フェード中かどうか（フェード中の二重入力防止用）
    bool IsFading() const { return state != FadeState::None; }

private:
    FadeState state = FadeState::None;
    ModeState nextMode = ModeState::TitleMode;
    float alpha = 0.0f;
    float fadeSpeed = 500.0f;
};
