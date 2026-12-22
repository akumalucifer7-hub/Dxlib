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
#include "StageConfig.h"
#include"StageSelectScene.h"
#include "InputConfig.h"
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
    InputConfig::Instance().LoadOrCreateDefault(InputConfig::GetDefaultPath(ConfigFormat::Json));
    SetDrawScreen(DX_SCREEN_BACK);

    // 3. ゲーム管理変数 & シーン初期化
    GameScene gameScene;
    TitleScene titleScene;
    OptionScene optionScene;
    GameOverScene gameOverScene;
    FadeManager fader;
    StageSelectScene stageSelectScene;

    bool stageChanged = false;
    ModeState modeState = ModeState::TitleMode;
    StageID currentStage = StageID::NormalStage;
    auto& input = InputValidation::Instance();
    bool unlockedExtraStage = false;
    GameContext context;
    context.input = &input;

    bool showFps = true;
    bool isGraphicChanged = false;
    bool needGameReinit = false;

    // 起動時に重いモデル読み込みを完了させておく
    gameScene.InitGame(selectMode, screenWidth, screenHeight, currentStage);
    titleScene.Init();

    AudioManager::Instance().Load("Run", "Assets/Sounds/Run.mp3");
    AudioManager::Instance().Load("Hit", "Assets/Sounds/Hit.mp3");
    AudioManager::Instance().Load("Parry", "Assets/Sounds/Parry.mp3");
    AudioManager::Instance().Load("Attack", "Assets/Sounds/Attack.mp3");
    AudioManager::Instance().Load("GunShot", "Assets/Sounds/GunShot.mp3");
	AudioManager::Instance().Load("TITLE", "Assets/Sounds/TITLE.mp3");
	AudioManager::Instance().Load("GAME", "Assets/Sounds/GAME.mp3");
    LONGLONG prevTime = GetNowHiPerformanceCount();
    AudioManager::Instance().Play("TITLE", DX_PLAYTYPE_LOOP, 0.5f);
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
        case ModeState::StageSelectMode:
            stageSelectScene.Update(input, context.deltaTime, screenWidth, screenHeight,
                fader, titleScene, currentStage, stageChanged);
            if (stageChanged)
            {
                needGameReinit = true;
                stageChanged = false;
            }
            stageSelectScene.Draw(screenWidth, screenHeight, gameScene, titleScene,
                currentStage, unlockedExtraStage);
            break;

        case ModeState::GameMode:
        {
            GameResult result = gameScene.GetGameResult();
            if (result == GameResult::GameOver)
            {
                // 敗北時：現在のステージを保持したままゲームオーバー画面へフェード遷移
                fader.StartTransition(ModeState::GameOverMode, 0.6f);
            }
            else if (result == GameResult::StageClear && !fader.IsFading())
            {
                if (currentStage == StageID::NormalStage)
                {
                    // 通常ステージクリア：暗転後にエクストラステージへ移行
                    currentStage = StageID::ExtraStage;
                    needGameReinit = true;
                    fader.StartTransition(ModeState::GameMode, 0.8f);
                }
                else
                {
                    // エクストラステージクリア：再戦時にエクストラステージへ進めるよう記録してタイトルへ
                    unlockedExtraStage = true;
                    currentStage = unlockedExtraStage ? StageID::ExtraStage : StageID::NormalStage;
                    needGameReinit = true;
                    fader.StartTransition(ModeState::TitleMode, 0.8f);
                }
            }
            else if (!fader.IsFading())
            {
                gameScene.UpdateGame(input, screenWidth, screenHeight);
                EffectManager::Instance().Update();
            }
            gameScene.DrawGame();
            break;
        }

        case ModeState::GameOverMode:
            gameOverScene.Update(input, screenWidth, screenHeight, fader);
            gameOverScene.Draw(screenWidth, screenHeight, gameScene);
            break;

        default:
            break;
        }

        // --- フェード暗転完了フレームでの実際のシーン切り替え ---
        ModeState nextTargetMode;
        if (fader.Update(context.deltaTime, nextTargetMode))
        {
            modeState = nextTargetMode;

            if (modeState == ModeState::TitleMode)
            {
                AudioManager::Instance().Stop("GAME");
                AudioManager::Instance().Play("TITLE", DX_PLAYTYPE_LOOP, 0.5f);

                StageID targetStage = unlockedExtraStage ? StageID::ExtraStage : StageID::NormalStage;
                if (currentStage != targetStage || needGameReinit)
                {
                    currentStage = targetStage;
                    gameScene.InitGame(selectMode, screenWidth, screenHeight, currentStage);
                    needGameReinit = false;
                }
                titleScene.Init();
            }
            else if (modeState == ModeState::StageSelectMode)
            {
                stageSelectScene.Init(currentStage, unlockedExtraStage);
            }
            else if (modeState == ModeState::OptionMode)
            {
                optionScene.Init(selectMode, showFps);
            }
            else if (modeState == ModeState::GameOverMode)
            {
                AudioManager::Instance().Stop("GAME");
                needGameReinit = true;
                gameOverScene.Init();
            }
            else if (modeState == ModeState::GameMode)
            {
                AudioManager::Instance().Stop("TITLE");
                AudioManager::Instance().Play("GAME", DX_PLAYTYPE_LOOP, 0.5f);

                if (needGameReinit || isGraphicChanged)
                {
                    gameScene.InitGame(selectMode, screenWidth, screenHeight, currentStage);
                    needGameReinit = false;
                    isGraphicChanged = false;
                }

                // カメラ暴発と床抜けを防ぐリセット処理
                SetMouseDispFlag(FALSE);
                SetMousePoint(screenWidth / 2, screenHeight / 2);
                input.ValidateInputUpdate();
                prevTime = GetNowHiPerformanceCount();
            }
        }

        fader.Draw(screenWidth, screenHeight);

        if (showFps)
        {
            DrawFormatString(10, 10, GetColor(255, 255, 255), "FPS: %.2f", GetFPS());
        }

        ScreenFlip();
    }

    // 5. 終了処理
    EffectManager::Instance().StopAll();
    EffectManager::Instance().Finalize();
    Effkseer_End();
    DxLib_End();
}