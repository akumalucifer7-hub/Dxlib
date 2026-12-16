#include "GameScene.h"
#include "UserInterface.h"
#include"StageConfig.h"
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
        enemy->Init(context);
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

    // 勝敗判定（プレイヤー死亡 または 全敵の死亡モーション完了）
    if (player.GetIsDeadMotionFinished())
    {
        gameResult = GameResult::GameOver;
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

    char posText[128];
    sprintf_s(posText, "現在の位置 [ X:%.2f  Y:%.2f  Z:%.2f ]", player.GetPos().x, player.GetPos().y, player.GetPos().z);

    int textWidth = GetDrawStringWidth(posText, (int)strlen(posText));
    int drawX = (1980 - textWidth) / 2;
    int drawY = 20;

    bool isBossBattle = (context.GetBossEnemy() != nullptr);
    gameUI.Draw(context, isBossBattle);

    DrawString(drawX, drawY, posText, GetColor(255, 0, 0));

    // いずれかの敵が被弾中なら Hit! 表示
    bool anyEnemyHit = false;
    for (const auto& enemy : enemies)
    {
        if (enemy && enemy->GetIsHit())
        {
            anyEnemyHit = true;
            break;
        }
    }

    if (anyEnemyHit)
    {
        DrawString(260, 500, "Hit!", GetColor(255, 0, 0));
    }
    else
    {
        DrawString(260, 500, "Not Hit!", GetColor(0, 255, 0));
    }

    if (player.GetIsHit())
    {
        DrawString(260, 550, "Villain Hit!", GetColor(255, 0, 0));
    }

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