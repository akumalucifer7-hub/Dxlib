#pragma once
#include <vector>
#include <memory>
#include "GameObject.h"
#include "Player.h"
#include "Villain.h"
#include "Field.h"
#include "Camera.h"
#include "InputValidation.h"
#include "GameContext.h"
#include "Animator.h"
#include "UserInterface.h"
#include "Bullet.h"
#include "EffectManager.h"
#include "StageConfig.h"

enum class GameResult
{
    None,       // 戦闘進行中
    GameOver,   // プレイヤー敗北
    StageClear  // 敵全滅（ステージクリア）
};

class GameScene
{
public:
    void InitGame(int selectMode, int SCREENWIDTH, int SCREENHEIGHT, StageID stageId = StageID::NormalStage);
    void UpdateGame(InputValidation& input, int SCREENWIDTH, int SCREENHEIGHT);
    void DrawGame();
    void DrawFieldOnly();

    GameResult GetGameResult() const { return gameResult; }
    StageID GetCurrentStageID() const { return currentStageId; }

private:
    std::vector<GameObject*> gameObjects;
    std::vector<std::unique_ptr<Character>> enemies;

    std::unique_ptr<Character> CreateEnemy(const EnemySpawnInfo& info);
    void ResolveEnemySeparation();

    GameContext CreateContext();
    GameContext context;
    int StartTime = 0;
    int ShadowMapHandle = -1;
    bool SetHighMode = false;
    Camera camera;
    Player player;
    Field field;
    GameUI gameUI;
    InputValidation inputValidation;
    Animator animator;
    VECTOR lightDir;
    bool isDebugDrawMode = false;

    StageID currentStageId = StageID::NormalStage;
    GameResult gameResult = GameResult::None;
};