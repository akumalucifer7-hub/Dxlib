#include "Winmain.h"
#include "GameContext.h"
#include <algorithm>
#include <windows.h>
#include "AudioManager.h"
#include "EffectManager.h"
#include "TitleScene.h"
#include "OptionScene.h"
#include "GameOverScene.h"
#include "FadeManager.h"

#pragma warning(disable: C4819)
using namespace DxLib;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // 1. グラフィックモード選択プロンプト
    int msgboxID = MessageBoxW(
        NULL,
        L"高画質モード(影あり・アンチエイリアス有効)で起動しますか？\n[いいえ]を選択すると低負荷モード(影なし)で起動します。",
        L"グラフィックモードを選択してください",
        MB_YESNO | MB_ICONQUESTION
    );

    if (msgboxID == IDCANCEL) return 0;

    int selectMode = (msgboxID == IDYES) ? 1 : 0;
    int screenWidth = (selectMode == 1) ? 1920 : 1280;
    int screenHeight = (selectMode == 1) ? 1080 : 720;

    // 2. DXライブラリ初期化
    SetUseCharSet(DX_CHARSET_UTF8);
    SetGraphMode(screenWidth, screenHeight, 32);
    SetUse3DFlag(TRUE);
    SetUseDirect3DVersion(DX_DIRECT3D_11);
    if (DxLib_Init() == -1) return -1;

    if (!EffectManager::Instance().Init(8000))
    {
        DxLib_End();
        return -1;
    }
    EffectManager::Instance().Load("MuzzleFlash", "Assets/Effects/muzzle_flash/muzzle_flash.efkefc", 0.5f);
    EffectManager::Instance().Load("HitSlash", "Assets/Effects/hit_slash/hit_slash.efkefc", 2.0f);
    SetDrawScreen(DX_SCREEN_BACK);

    // 3. ゲーム管理変数 & シーン初期化
    GameScene gameScene;
    TitleScene titleScene;
    OptionScene optionScene;
    GameOverScene gameOverScene;
    FadeManager fader;

    ModeState modeState = ModeState::TitleMode;
    InputValidation& input = InputValidation::Instance();
    GameContext context;
    context.input = &input;

    bool showFps = true;
    bool isGraphicChanged = false;
    bool needGameReinit = false; // ゲームオーバー後のリトライ時などに true

    // 起動時に重いモデル読み込みを完了させておく
    gameScene.InitGame(selectMode, screenWidth, screenHeight);
    titleScene.Init();

    AudioManager::Instance().Load("Run", "Assets/Sounds/Run.mp3");
    AudioManager::Instance().Load("Hit", "Assets/Sounds/Hit.mp3");
    AudioManager::Instance().Load("Parry", "Assets/Sounds/Parry.mp3");
    AudioManager::Instance().Load("Attack", "Assets/Sounds/Attack.mp3");
    AudioManager::Instance().Load("GunShot", "Assets/Sounds/GunShot.mp3");

    LONGLONG prevTime = GetNowHiPerformanceCount();

    // 4. メインゲームループ
    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0 && modeState != ModeState::ExitMode)
    {
        ClearDrawScreen();
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        // --- デルタタイム計算 ---
        LONGLONG currentTime = GetNowHiPerformanceCount();
        float rawDeltaTime = static_cast<float>(currentTime - prevTime) / 1000000.0f;
        prevTime = currentTime;
        context.deltaTime = (std::min)(rawDeltaTime, 0.1f);

        // --- 入力更新 ---
        input.ValidateInputUpdate();

        // --- 各シーンの更新 & 描画 ---
        switch (modeState)
        {
        case ModeState::TitleMode:
            titleScene.Update(input, context.deltaTime, screenWidth, screenHeight, fader);
            titleScene.Draw(screenWidth, screenHeight, gameScene);
            break;

        case ModeState::OptionMode:
            optionScene.Update(input, context.deltaTime, screenWidth, screenHeight,
                fader, titleScene, selectMode, showFps, isGraphicChanged);
            optionScene.Draw(screenWidth, screenHeight, gameScene, titleScene, selectMode, showFps);
            break;

        case ModeState::GameMode:
            if (gameScene.GetIsGameOver())
            {
                // ゲームオーバー時もフェードアウトで遷移
                fader.StartTransition(ModeState::GameOverMode, 0.6f);
            }
            else if (!fader.IsFading())
            {
                gameScene.UpdateGame(input, screenWidth, screenHeight);
                EffectManager::Instance().Update();
            }
            gameScene.DrawGame();
            break;

        case ModeState::GameOverMode:
            gameOverScene.Update(input, screenWidth, screenHeight, fader);
            gameOverScene.Draw(screenWidth, screenHeight, gameScene);
            break;

        default:
            break;
        }

        // --- フェード更新と「暗転完了フレーム」での実際のシーン切り替え ---
        ModeState nextTargetMode;
        if (fader.Update(context.deltaTime, nextTargetMode))
        {
            modeState = nextTargetMode;

            if (modeState == ModeState::TitleMode)
            {
                titleScene.Init();
            }
            else if (modeState == ModeState::OptionMode)
            {
                optionScene.Init(selectMode, showFps);
            }
            else if (modeState == ModeState::GameOverMode)
            {
                needGameReinit = true; // 次回ゲーム開始時に再初期化が必要
                gameOverScene.Init();
            }
            else if (modeState == ModeState::GameMode)
            {
                // リトライ時、またはオプションで画質を変更した場合は再初期化
                if (needGameReinit || isGraphicChanged)
                {
                    gameScene.InitGame(selectMode, screenWidth, screenHeight);
                    needGameReinit = false;
                    isGraphicChanged = false;
                }

                // 戦闘シーン移行直後のカメラ暴発と床抜けを防ぐリセット処理
                SetMouseDispFlag(FALSE);
                SetMousePoint(screenWidth / 2, screenHeight / 2);
                input.ValidateInputUpdate();
                prevTime = GetNowHiPerformanceCount();
            }
        }

        // 最前面にフェード用の黒幕を描画
        fader.Draw(screenWidth, screenHeight);

        if (showFps)
        {
            DrawFormatString(10, 10, GetColor(255, 255, 255), "FPS: %.2f", GetFPS());
        }

        ScreenFlip();
    }

    // 5. 終了処理
    EffectManager::Instance().Finalize();
    Effkseer_End();
    DxLib_End();
    return 0;
}