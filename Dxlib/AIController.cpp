#include "AIController.h"
#include "Character.h"
#include "Player.h"
#include "Field.h" // ★追加
#include "GameContext.h"
#include <cmath>
#include <cstdlib>

AIController::AIController()
{
    currentMode = AIMode::Idle;
    stateTimer = 0.0f;
    attackCooldown = 0.0f;
    keepTypeTimer = 0.0f;
    currentKeepType = KeepDistType::Back;
    currentWaypointIndex = 0;
    pathUpdateTimer = 0.0f;
}

CommandState AIController::GetCommand(const Character& owner, const GameContext& context) const
{
    CommandState cmd;
    if (!context.player) return cmd;

    float deltaTime = context.deltaTime;

    if (stateTimer > 0.0f) stateTimer -= deltaTime;
    if (attackCooldown > 0.0f) attackCooldown -= deltaTime;
    if (pathUpdateTimer > 0.0f) pathUpdateTimer -= deltaTime;

    // プレイヤーとの相対位置計算
    VECTOR myPos = owner.GetPos();
    VECTOR playerPos = context.player->GetPos();
    VECTOR toPlayer = VSub(playerPos, myPos);
    toPlayer.y = 0.0f;
    float distToPlayer = VSize(toPlayer);

    UpdateAIMode(owner, context, distToPlayer);

    // モードごとのコマンド生成
    switch (currentMode)
    {
    case AIMode::Approach:
    {
        VECTOR targetPos = playerPos;

        if (context.field)
        {
            // 0.3秒ごとにA*で最新経路を再計算（負荷軽減しつつプレイヤーの移動に追従）
            if (pathUpdateTimer <= 0.0f || currentPath.empty())
            {
                currentPath = context.field->FindPath(myPos, playerPos);
                currentWaypointIndex = 0;
                pathUpdateTimer = 0.3f;
            }

            // 現在のウェイポイントに十分近づいたら次のウェイポイントへ進める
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
            cmd.moveX = dir.x;
            cmd.moveY = dir.z;

            // 移動中は進行方向（柱を回り込む方向）へ向く
            float moveAngle = atan2f(dir.x, dir.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(moveAngle);
        }
        break;
    }

    case AIMode::Attack:
    {
        // 攻撃時はプレイヤーの方向へ向き直す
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
        // 牽制中は常にプレイヤーを見据える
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
        // 待機中もプレイヤーの方向を向く
        if (distToPlayer > 0.001f)
        {
            float targetAngle = atan2f(toPlayer.x, toPlayer.z) + DX_PI_F;
            const_cast<Character&>(owner).SetAngle(targetAngle);
        }
        break;
    }

    return cmd;
}

// ※ UpdateKeepDistanceBehavior と UpdateAIMode は既存のコードのまま変更不要です
void AIController::UpdateAIMode(const Character& owner, const GameContext& context, float distToPlayer) const
{
    Character::CharacterStateID currentState = owner.GetCurrentStateID();

    // 攻撃動作中（Attack1 〜 Attack4）のコンボ判断
    if (currentState == Character::CharacterStateID::Attack1 ||
        currentState == Character::CharacterStateID::Attack2 ||
        currentState == Character::CharacterStateID::Attack3 ||
        currentState == Character::CharacterStateID::Attack4)
    {
        // ★ 1. キャラクター固有の最大コンボ数（Villainなら2段など）に達している場合はコンボを終了
        if (owner.GetComboStep() >= owner.GetMaxComboSteps())
        {
            currentMode = AIMode::CoolingDown;
            return;
        }

        float normTime = owner.GetAnimNormalizedTime();

        // ★ 2. アニメーション後半（0.2f 〜 0.9f）まで攻撃入力を維持し、確実に次段を予約させる
        if (normTime >= 0.2f && normTime <= 0.9f)
        {
            if (distToPlayer <= attackRange + 8.0f)
            {
                currentMode = AIMode::Attack; // cmd.isAttack = true を維持
                return;
            }
        }

        currentMode = AIMode::CoolingDown;
        return;
    }

    // 被弾・落下中
    if (currentState == Character::CharacterStateID::Damage1 ||
        currentState == Character::CharacterStateID::Fall)
    {
        currentMode = AIMode::Idle;
        return;
    }

    // クールダウン中（攻撃と攻撃の間の間合い調整）
    if (attackCooldown > 0.0f)
    {
        if (distToPlayer < keepDistMin + 4.0f)
        {
            currentMode = AIMode::KeepDistance;
        }
        else
        {
            currentMode = AIMode::CoolingDown;
        }
        return;
    }

    // 通常時の攻撃始動判定
    if (distToPlayer <= attackRange)
    {
        currentMode = AIMode::Attack;
        // 1コンボ出し切った後のクールダウン時間（1.0〜1.8秒）
        attackCooldown = 1.0f + (rand() % 80 / 100.0f);
    }
    else if (distToPlayer <= detectionRange)
    {
        currentMode = AIMode::Approach;
    }
    else
    {
        currentMode = AIMode::Idle;
    }
}

void AIController::UpdateKeepDistanceBehavior(float deltaTime) const
{
    keepTypeTimer -= deltaTime;
    if (keepTypeTimer <= 0.0f)
    {
        // 0.4秒〜0.8秒間隔で行動パターンをランダムに選ぶ
        keepTypeTimer = 0.4f + (rand() % 40 / 100.0f);

        int roll = rand() % 100;
        if (roll < 40)
        {
            currentKeepType = KeepDistType::Back;        // 40% で後退
        }
        else if (roll < 65)
        {
            currentKeepType = KeepDistType::StrafeLeft;  // 25% で左移動
        }
        else if (roll < 90)
        {
            currentKeepType = KeepDistType::StrafeRight; // 25% で右移動
        }
        else
        {
            currentKeepType = KeepDistType::Watch;       // 10% で立ち止まり
        }
    }
}