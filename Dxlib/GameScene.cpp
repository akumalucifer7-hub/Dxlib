#include "GameScene.h"
#include "UserInterface.h"
#include"StageConfig.h"
#include"AIController.h"

#include "InputConfig.h"
std::unique_ptr<Character> GameScene::CreateEnemy(const EnemySpawnInfo& info)
{
    std::unique_ptr<Character> enemy;

    switch (info.type)
    {
    case EnemyType::DualBladeBoss:
        enemy = std::make_unique<Villain>();
        break;
    case EnemyType::LightSoldier:
        enemy = std::make_unique<Villain>();
        break;
    case EnemyType::HeavyKnight:
        enemy = std::make_unique<Villain>();
        break;
    }

    if (enemy)
    {
        enemy->SetPos(info.spawnPos);
        enemy->SetMaxHP(info.maxHP);
        enemy->SetMaxComboSteps(info.maxComboSteps);
        enemy->SetIsBoss(info.isBoss);
    }
    return enemy;
}

void GameScene::InitGame(int selectMode, int SCREENWIDTH, int SCREENHEIGHT, StageID stageId)
{
    currentStageId = stageId;
    gameResult = GameResult::None;

    StageConfig config = GetStageConfig(stageId);

    switch (selectMode)
    {
    case 0:
        SetHighMode = false;
        break;
    case 1:
        SetHighMode = true;
        break;
    }

    if (ShadowMapHandle != -1)
    {
        DeleteShadowMap(ShadowMapHandle);
        ShadowMapHandle = -1;
    }

    if (SetHighMode)
    {
        SetFullSceneAntiAliasingMode(8, 8);
        ShadowMapHandle = MakeShadowMap(2048, 2048);
        SetShadowMapDrawArea(ShadowMapHandle, VGet(-200.0f, -200.0f, -200.0f), VGet(200.0f, 200.0f, 200.0f));
    }
    else
    {
        SetFullSceneAntiAliasingMode(4, 4);
    }

    gameObjects.clear();
    enemies.clear();
    AIController::ResetAttackToken();
    EffectManager::Instance().StopAll();

    player.ResetLifeState();
    gameObjects.push_back(&player);
    gameObjects.push_back(&field);

    // ステージ設定に定義された敵をすべて生成して登録
    for (const auto& info : config.enemies)
    {
        auto enemy = CreateEnemy(info);
        if (enemy)
        {
            gameObjects.push_back(enemy.get());
            enemies.push_back(std::move(enemy));
        }
    }

    context = CreateContext();
    camera.initCamera(SCREENWIDTH, SCREENHEIGHT);

    // ステージ設定に応じたフィールド読み込みとA*グリッド再構築
    field.LoadStageField(config);

    for (GameObject* obj : gameObjects)
    {
        obj->Init(context);
    }

    SetGlobalAmbientLight(GetColorF(0.5f, 0.5f, 0.5f, 1.0f));

    VECTOR lightDir = VGet(0.5f, -0.5f, 0.5f);
    SetLightDirection(lightDir);
    if (SetHighMode)
    {
        SetShadowMapLightDirection(ShadowMapHandle, lightDir);
    }
    SetLightDifColor(GetColorF(1.0f, 1.0f, 1.0f, 1.0f));
}

void GameScene::UpdateGame(InputValidation& input, int SCREENWIDTH, int SCREENHEIGHT)
{
    isDebugDrawMode = false;
    context = CreateContext();
    context.input = &input;
    context.animator = &animator;

    StartTime = GetNowCount();
    camera.updateCamera(SCREENWIDTH, SCREENHEIGHT, player.GetPos(), field, input);

    for (GameObject* obj : gameObjects)
    {
        obj->Update(context);
    }

    // プレイヤー vs 全生存敵の衝突・パリィ・ダメージ解決
    for (auto& enemy : enemies)
    {
        if (!enemy || enemy->GetIsDead()) continue;
        CharacterCollision::ResolveCharacterCollisions(player, *enemy, context);
    }

    // 敵同士が同じ座標に重ならないよう押し離す
    ResolveEnemySeparation();

    while (GetNowCount() - StartTime < 16)
    {
        Sleep(1);
    }
    StartTime = GetNowCount();

    if (input.IsKeyPressed(KEY_INPUT_F1))
    {
        isDebugDrawMode = true;
    }

    if (player.GetIsDeadMotionFinished())
    {
        gameResult = GameResult::GameOver;
        EffectManager::Instance().StopAll();
    }
    else
    {
        bool allDead = true;
        for (const auto& enemy : enemies)
        {
            if (enemy && !enemy->GetIsDeadMotionFinished())
            {
                allDead = false;
                break;
            }
        }
        if (allDead)
        {
            gameResult = GameResult::StageClear;
            EffectManager::Instance().StopAll();
        }
    }

    BulletManager::Instance().Update(context);
}

void GameScene::ResolveEnemySeparation()
{
    const float minSeparation = 7.0f;

    for (size_t i = 0; i < enemies.size(); ++i)
    {
        if (!enemies[i] || enemies[i]->GetIsDead()) continue;

        for (size_t j = i + 1; j < enemies.size(); ++j)
        {
            if (!enemies[j] || enemies[j]->GetIsDead()) continue;

            VECTOR posA = enemies[i]->GetPos();
            VECTOR posB = enemies[j]->GetPos();
            VECTOR diff = VSub(posA, posB);
            diff.y = 0.0f;

            float dist = VSize(diff);
            if (dist < minSeparation)
            {
                VECTOR pushDir = (dist > 0.001f) ? VScale(diff, 1.0f / dist) : VGet(1.0f, 0.0f, 0.0f);
                float overlap = (minSeparation - dist) * 0.5f;

                VECTOR nextA = field.WallCollision(posA, VScale(pushDir, overlap));
                VECTOR nextB = field.WallCollision(posB, VScale(pushDir, -overlap));

                posA.x = nextA.x;
                posA.z = nextA.z;
                posB.x = nextB.x;
                posB.z = nextB.z;

                enemies[i]->SetPos(posA);
                enemies[j]->SetPos(posB);
            }
        }
    }
}

void GameScene::DrawGame()
{
    if (SetHighMode)
    {
        ShadowMap_DrawSetup(ShadowMapHandle);
        for (GameObject* obj : gameObjects)
        {
            obj->Draw();
        }
        ShadowMap_DrawEnd();
        SetUseShadowMap(0, ShadowMapHandle);
    }

    for (GameObject* obj : gameObjects)
    {
        obj->Draw();
    }

    BulletManager::Instance().Draw();
    EffectManager::Instance().Draw();

    if (SetHighMode)
    {
        SetUseShadowMap(0, -1);
    }

  

    bool isBossBattle = (context.GetBossEnemy() != nullptr);
    gameUI.Draw(context, isBossBattle);


    // いずれかの敵が被弾中なら Hit! 表示
    bool anyEnemyHit = false;
   

    if (isDebugDrawMode)
    {
        SetUseZBuffer3D(FALSE);

        player.DrawDebug();
        for (auto& enemy : enemies)
        {
            if (enemy) enemy->DrawDebug();
        }

        SetUseZBuffer3D(TRUE);
        DrawString(10, 10, "[Debug Mode] Hitbox Visualizer Active (F1 to Toggle)", GetColor(255, 255, 255));
        // --- パリィデバッグ情報 ---
    {
        const int debugX = 20;
        int debugY = 120;
        const int lineH = 22;
        const unsigned int white = GetColor(255, 255, 255);
        const unsigned int yellow = GetColor(255, 255, 0);
        const unsigned int red = GetColor(255, 80, 80);
        const unsigned int green = GetColor(80, 255, 80);

        DrawFormatString(debugX, debugY, yellow,
            "[PLAYER] State:%d  Anim:%d (Norm:%.2f End:%d)",
            static_cast<int>(player.GetCurrentStateID()),
            player.GetCurrentAnimID(),
            player.GetAnimNormalizedTime(),
            player.GetIsAnimationEnd() ? 1 : 0);
        debugY += lineH;

        DrawFormatString(debugX, debugY, (player.GetParryTimer() > 0.0f) ? green : white,
            "[PLAYER] ParryTimer:%.3f  Invincible:%d  IsHit:%d  Melee:%d",
            player.GetParryTimer(),
            player.GetIsInvincible() ? 1 : 0,
            player.GetIsHit() ? 1 : 0,
            player.GetIsMeleeAttacking() ? 1 : 0);
        debugY += lineH + 6;

        for (size_t i = 0; i < enemies.size(); ++i)
        {
            const auto& enemy = enemies[i];
            if (!enemy) continue;

            AABB enemyAtkAABB;
            bool hasAtkAABB = enemy->GetCurrentAttackAABB(enemyAtkAABB);
            bool overlapWithPlayer = hasAtkAABB && CheckAABBOverlap(enemyAtkAABB, player.GetHurtboxAABB());

            DrawFormatString(debugX, debugY, enemy->GetIsDead() ? red : yellow,
                "[ENEMY %zu] State:%d  Anim:%d (Norm:%.2f)  IsBoss:%d  Dead:%d",
                i,
                static_cast<int>(enemy->GetCurrentStateID()),
                enemy->GetCurrentAnimID(),
                enemy->GetAnimNormalizedTime(),
                enemy->GetIsBoss() ? 1 : 0,
                enemy->GetIsDead() ? 1 : 0);
            debugY += lineH;

            DrawFormatString(debugX, debugY, (!enemy->GetHasHitTarget()) ? green : red,
                "          HasHitTarget:%d  Melee:%d  Invincible:%d  AtkAABB:%d  Overlap:%d",
                enemy->GetHasHitTarget() ? 1 : 0,
                enemy->GetIsMeleeAttacking() ? 1 : 0,
                enemy->GetIsInvincible() ? 1 : 0,
                hasAtkAABB ? 1 : 0,
                overlapWithPlayer ? 1 : 0);
            debugY += lineH + 4;
        }
        {
            const auto& cfg = InputConfig::Instance();
            const auto& atk = cfg.GetBinding(GameAction::Attack);
            const auto& fwd = cfg.GetBinding(GameAction::MoveForward);

            DrawFormatString(10, 10, GetColor(255, 255, 0),
                "[InputConfig] Attack: Key=%s / Mouse=%s / Pad=%s",
                InputConfig::KeyCodeToString(atk.keyCode),
                InputConfig::MouseToString(atk.mouseButton),
                InputConfig::GamepadToString(atk.gamepad));

            DrawFormatString(10, 30, GetColor(255, 255, 0),
                "[InputConfig] MoveForward: Key=%s  |  PadConnected=%d",
                InputConfig::KeyCodeToString(fwd.keyCode),
                InputValidation::Instance().IsControllerConnected() ? 1 : 0);

            DrawFormatString(10, 50, GetColor(255, 160, 160),
                "[InputConfig] LastError: %s",
                cfg.GetLastError().empty() ? "(none)" : cfg.GetLastError().c_str());
        }
    }
    }
}

void GameScene::DrawFieldOnly()
{
    field.Draw();
}

GameContext GameScene::CreateContext()
{
    GameContext ctx;
    ctx.field = &field;
    ctx.input = &inputValidation;
    ctx.animator = &animator;
    ctx.camera = &camera;
    ctx.player = &player;
    ctx.enemies = &enemies;
    
    // 既存UI（GameUI等）が context.villain を参照する場合の互換ポインタを設定
    Character* boss = ctx.GetBossEnemy();
    if (!boss && !enemies.empty())
    {
        boss = enemies[0].get();
    }
    ctx.villain = dynamic_cast<Villain*>(boss);

    return ctx;
}