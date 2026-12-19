// AIController.h

#pragma once
#include "IController.h"
#include "DxLib.h"
#include <vector>

class AIController : public IController
{
public:
    enum class AIMode
    {
        Idle,
        Approach,
        Attack,
        KeepDistance,
        CoolingDown
    };

    enum class KeepDistType
    {
        Back,       // 後退
        StrafeLeft, // 左移動
        StrafeRight,// 右移動
        Watch       // 敵対対象の観察
    };

    AIController();
    ~AIController() override;

    CommandState GetCommand(const Character& owner, const GameContext& context) const override;

    // ステージ切り替え・リトライ時に呼ぶと安全
    static void ResetAttackToken();

private:
    // ★ 全AIで共有する攻撃権管理
    static const AIController* currentAttacker; // 現在攻撃権を持っているAI
    static int nextGlobalAttackTimeMs;          // 次に誰かが攻撃可能になる時刻(ms)
    static constexpr int globalCooldownMs = 1000; // 攻撃終了後、次の敵が攻撃するまでの間隔(1.0秒)

    bool TryAcquireAttackToken() const;
    void ReleaseAttackToken() const;

    // 追跡経路の管理用変数
    mutable std::vector<VECTOR> currentPath;
    mutable int currentWaypointIndex = 0;
    mutable float pathUpdateTimer = 0.0f;

    mutable AIMode currentMode = AIMode::Idle;
    mutable float stateTimer = 0.0f;
    mutable float attackCooldown = 0.0f;

    // 牽制行動のバリエーション管理用変数
    mutable KeepDistType currentKeepType = KeepDistType::Back;
    mutable float keepTypeTimer = 0.0f;

    const float detectionRange = 150.0f;
    const float attackRange = 10.0f;
    const float keepDistMin = 15.0f;

    void UpdateAIMode(const Character& owner, const GameContext& context, float distToPlayer) const;
    void UpdateKeepDistanceBehavior(float deltaTime) const;
};