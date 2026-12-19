#include "AIController.h"
#include "Character.h"
#include "Player.h"
#include "Field.h"
#include "GameContext.h"
#include <cmath>
#include <cstdlib>

namespace
{
    // 1. 敵ごとにプレイヤー周囲の別々の位置（包囲ポイント）を目標にする
    VECTOR CalcFlankTargetPos(const Character& owner, const GameContext& context, const VECTOR& playerPos)
    {
        if (!context.enemies || context.enemies->size() <= 1)
        {
            return playerPos;
        }

        int myIndex = 0;
        int aliveCount = 0;
        for (const auto& enemy : *context.enemies)
        {
            if (!enemy || enemy->GetIsDead()) continue;
            if (enemy.get() == &owner)
            {
                myIndex = aliveCount;
            }
            aliveCount++;
        }

        // 生存敵が1体だけなら直接プレイヤーを目指す
        if (aliveCount <= 1)
        {
            return playerPos;
        }

        // 0番目の敵は正面（プレイヤー位置）、それ以外は周囲に角度を分散させる
        if (myIndex == 0)
        {
            return playerPos;
        }

        float angleStep = (2.0f * DX_PI_F) / static_cast<float>(aliveCount);
        float offsetAngle = angleStep * static_cast<float>(myIndex);
        float flankRadius = 14.0f; // プレイヤーからどれだけ横にずらして回り込むか

        VECTOR offset = VGet(sinf(offsetAngle) * flankRadius, 0.0f, cosf(offsetAngle) * flankRadius);
        return VAdd(playerPos, offset);
    }

    // 2. 近くにいる他の敵から自然に離れるベクトル（分離力）を計算する
    VECTOR CalcSeparationDir(const Character& owner, const GameContext& context)
    {
        VECTOR separation = VGet(0.0f, 0.0f, 0.0f);
        if (!context.enemies) return separation;

        const float separationRadius = 18.0f; // この距離以内の仲間を避ける
        VECTOR myPos = owner.GetPos();

        for (const auto& enemy : *context.enemies)
        {
            if (!enemy || enemy.get() == &owner || enemy->GetIsDead()) continue;

            VECTOR diff = VSub(myPos, enemy->GetPos());
            diff.y = 0.0f;
            float dist = VSize(diff);

            if (dist > 0.001f && dist < separationRadius)
            {
                // 近いほど強く押し離す
                float weight = (separationRadius - dist) / separationRadius;
                VECTOR pushDir = VScale(diff, 1.0f / dist);
                separation = VAdd(separation, VScale(pushDir, weight));
            }
        }
        return separation;
    }
}

// 静的メンバの初期化
const AIController* AIController::currentAttacker = nullptr;
int AIController::nextGlobalAttackTimeMs = 0;

AIController::AIController()
{
    currentMode = AIMode::Idle;
    stateTimer = 0.0f;
    keepTypeTimer = 0.0f;
    currentKeepType = KeepDistType::Back;
    currentWaypointIndex = 0;

    attackCooldown = (rand() % 120) / 100.0f;
    pathUpdateTimer = (rand() % 30) / 100.0f;
}

AIController::~AIController()
{
    ReleaseAttackToken();
}

void AIController::ResetAttackToken()
{
    currentAttacker = nullptr;
    nextGlobalAttackTimeMs = 0;
}

bool AIController::TryAcquireAttackToken() const
{
    if (currentAttacker == this)
    {
        return true;
    }

    if (currentAttacker != nullptr)
    {
        return false;
    }

    if (GetNowCount() < nextGlobalAttackTimeMs)
    {
        return false;
    }

    currentAttacker = this;
    return true;
}

void AIController::ReleaseAttackToken() const
{
    if (currentAttacker == this)
    {
        currentAttacker = nullptr;
        nextGlobalAttackTimeMs = GetNowCount() + globalCooldownMs;
    }
}

CommandState AIController::GetCommand(const Character& owner, const GameContext& context) const
{
    CommandState cmd;
    if (!context.player || owner.GetIsDead())
    {
        ReleaseAttackToken();
        return cmd;
    }

    float deltaTime = context.deltaTime;

    if (stateTimer > 0.0f) stateTimer -= deltaTime;
    if (attackCooldown > 0.0f) attackCooldown -= deltaTime;
    if (pathUpdateTimer > 0.0f) pathUpdateTimer -= deltaTime;

    VECTOR myPos = owner.GetPos();
    VECTOR playerPos = context.player->GetPos();
    VECTOR toPlayer = VSub(playerPos, myPos);
    toPlayer.y = 0.0f;
    float distToPlayer = VSize(toPlayer);

    UpdateAIMode(owner, context, distToPlayer);

    switch (currentMode)
    {
    case AIMode::Approach:
    {
        // 敵ごとにずらした目標座標を計算（ただし攻撃範囲付近まで来たらプレイヤー本体を狙う）
        VECTOR goalPos = (distToPlayer > attackRange + 6.0f)
            ? CalcFlankTargetPos(owner, context, playerPos)
            : playerPos;

        VECTOR targetPos = goalPos;

        if (context.field)
        {
            if (pathUpdateTimer <= 0.0f)
            {
                currentPath = context.field->FindPath(myPos, goalPos);
                // ずらした目標が壁の中などで経路が見つからない場合は playerPos で再検索
                if (currentPath.empty())
                {
                    currentPath = context.field->FindPath(myPos, playerPos);
                }
                currentWaypointIndex = 0;
                pathUpdateTimer = 0.3f;
            }

            while (currentWaypointIndex < static_cast<int>(currentPath.size()))
            {
                VECTOR toWp = VSub(currentPath[currentWaypointIndex], myPos);
                toWp.y = 0.0f;
                if (VSize(toWp) < 4.0f)
                {
                    currentWaypointIndex++;
                }
                else
                {
                    break;
                }
            }

            if (currentWaypointIndex < static_cast<int>(currentPath.size()))
            {
                targetPos = currentPath[currentWaypointIndex];
            }
        }

        VECTOR toTarget = VSub(targetPos, myPos);
        toTarget.y = 0.0f;
        if (VSize(toTarget) > 0.001f)
        {
            VECTOR dir = VNorm(toTarget);

            // ★ 他の敵から離れる分離ベクトルを合成する
            VECTOR sep = CalcSeparationDir(owner, context);
            dir = VAdd(dir, VScale(sep, 0.8f)); // 0.8f は避ける強さ（大きいほど大きく広がる）

            if (VSize(dir) > 0.001f)
            {
                dir = VNorm(dir);
            }

            cmd.moveX = dir.x;
            cmd.moveY = dir.z;

            float moveAngle = atan2f(dir.x, dir.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(moveAngle);
        }
        break;
    }

    case AIMode::Attack:
    {
        if (distToPlayer > 0.001f)
        {
            float targetAngle = atan2f(toPlayer.x, toPlayer.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(targetAngle);
        }
        cmd.isAttack = true;
        break;
    }

    case AIMode::KeepDistance:
    {
        if (distToPlayer > 0.001f)
        {
            float targetAngle = atan2f(toPlayer.x, toPlayer.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(targetAngle);
        }

        UpdateKeepDistanceBehavior(deltaTime);

        if (distToPlayer > 0.001f)
        {
            VECTOR forward = VNorm(toPlayer);
            VECTOR left = VGet(-forward.z, 0.0f, forward.x);

            switch (currentKeepType)
            {
            case KeepDistType::Back:
                cmd.moveX = -forward.x * 0.7f;
                cmd.moveY = -forward.z * 0.7f;
                break;

            case KeepDistType::StrafeLeft:
                cmd.moveX = left.x * 0.5f;
                cmd.moveY = left.z * 0.5f;
                break;

            case KeepDistType::StrafeRight:
                cmd.moveX = -left.x * 0.5f;
                cmd.moveY = -left.z * 0.5f;
                break;

            case KeepDistType::Watch:
            default:
                cmd.moveX = 0.0f;
                cmd.moveY = 0.0f;
                break;
            }
        }
        break;
    }

    case AIMode::CoolingDown:
    case AIMode::Idle:
    default:
        if (distToPlayer > 0.001f)
        {
            float targetAngle = atan2f(toPlayer.x, toPlayer.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(targetAngle);
        }
        break;
    }

    return cmd;
}

void AIController::UpdateAIMode(const Character& owner, const GameContext& context, float distToPlayer) const
{
    AIMode prevMode = currentMode;

    // 0. 他の生存敵が攻撃中かどうかを直接チェック
    bool isOtherEnemyAttacking = false;
    if (context.enemies)
    {
        for (const auto& enemy : *context.enemies)
        {
            if (enemy && enemy.get() != &owner && !enemy->GetIsDead() && enemy->GetIsMeleeAttacking())
            {
                isOtherEnemyAttacking = true;
                break;
            }
        }
    }

    // 1. 自身が攻撃モーション中
    if (owner.GetIsMeleeAttacking())
    {
        nextGlobalAttackTimeMs = GetNowCount() + globalCooldownMs;

        if (owner.GetComboStep() >= owner.GetMaxComboSteps())
        {
            ReleaseAttackToken();
            currentMode = AIMode::CoolingDown;
            return;
        }

        float normTime = owner.GetAnimNormalizedTime();
        if (normTime >= 0.2f && normTime <= 0.9f && distToPlayer <= attackRange + 8.0f)
        {
            currentMode = AIMode::Attack;
            return;
        }

        currentMode = AIMode::CoolingDown;
        return;
    }

    // 攻撃中でないのに自分が攻撃権を持っていたら解放
    if (currentAttacker == this)
    {
        ReleaseAttackToken();
    }

    // 2. 被弾・落下・死亡時は待機
    Character::CharacterStateID currentState = owner.GetCurrentStateID();
    if (currentState == Character::CharacterStateID::Damage1 ||
        currentState == Character::CharacterStateID::Fall ||
        currentState == Character::CharacterStateID::Death)
    {
        currentMode = AIMode::Idle;
        return;
    }

    // 3. 自身のクールダウン中、または他の敵が攻撃中
    if (attackCooldown > 0.0f || isOtherEnemyAttacking)
    {
        // 境界でのガタつきを防ぐため、KeepDistance中は少し離れるまで維持する
        float keepThreshold = (prevMode == AIMode::KeepDistance) ? (keepDistMin + 8.0f) : (keepDistMin + 4.0f);

        if (distToPlayer < keepThreshold)
        {
            currentMode = AIMode::KeepDistance;
        }
        else
        {
            // すでに十分離れているなら、さらに逃げずにその場で様子を見る
            currentMode = AIMode::CoolingDown;
        }
        return;
    }

    // 4. 攻撃範囲内に入ったとき、攻撃権の取得を試みる
    if (distToPlayer <= attackRange)
    {
        if (TryAcquireAttackToken())
        {
            currentMode = AIMode::Attack;
            attackCooldown = 1.2f + (rand() % 80 / 100.0f);
        }
        else
        {
            currentMode = AIMode::KeepDistance;
        }
    }
    else if (distToPlayer <= detectionRange)
    {
        currentMode = AIMode::Approach;
    }
    else
    {
        currentMode = AIMode::Idle;
    }

    // Approach に切り替わった瞬間は古いA*経路を破棄し、即座に最新経路を計算させる
    if (currentMode == AIMode::Approach && prevMode != AIMode::Approach)
    {
        currentPath.clear();
        currentWaypointIndex = 0;
        pathUpdateTimer = 0.0f;
    }
}

void AIController::UpdateKeepDistanceBehavior(float deltaTime) const
{
    keepTypeTimer -= deltaTime;
    if (keepTypeTimer <= 0.0f)
    {
        // 切替間隔を 1.0〜1.8 秒に伸ばし、動きのブレを抑える
        keepTypeTimer = 1.0f + (rand() % 80 / 100.0f);

        int roll = rand() % 100;
        if (roll < 35)
        {
            currentKeepType = KeepDistType::Back;
        }
        else if (roll < 65)
        {
            currentKeepType = KeepDistType::StrafeLeft;
        }
        else if (roll < 95)
        {
            currentKeepType = KeepDistType::StrafeRight;
        }
        else
        {
            currentKeepType = KeepDistType::Watch;
        }
    }
}