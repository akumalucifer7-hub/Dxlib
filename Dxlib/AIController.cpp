#include "AIController.h"
#include "Character.h"
#include "Player.h"
#include "Field.h"
#include "GameContext.h"
#include <cmath>
#include <cstdlib>

AIController::AIController()
{
    currentMode = AIMode::Idle;
    stateTimer = 0.0f;
    keepTypeTimer = 0.0f;
    currentKeepType = KeepDistType::Back;
    currentWaypointIndex = 0;

    // 複数敵の同時攻撃・同フレームA*探索を分散させるための初期ランダム遅延
    attackCooldown = (rand() % 120) / 100.0f;
    pathUpdateTimer = (rand() % 30) / 100.0f;
}

CommandState AIController::GetCommand(const Character& owner, const GameContext& context) const
{
    CommandState cmd;
    if (!context.player || owner.GetIsDead()) return cmd;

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
        VECTOR targetPos = playerPos;

        if (context.field)
        {
            if (pathUpdateTimer <= 0.0f || currentPath.empty())
            {
                currentPath = context.field->FindPath(myPos, playerPos);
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
    Character::CharacterStateID currentState = owner.GetCurrentStateID();

    if (currentState == Character::CharacterStateID::Attack1 ||
        currentState == Character::CharacterStateID::Attack2 ||
        currentState == Character::CharacterStateID::Attack3 ||
        currentState == Character::CharacterStateID::Attack4)
    {
        if (owner.GetComboStep() >= owner.GetMaxComboSteps())
        {
            currentMode = AIMode::CoolingDown;
            return;
        }

        float normTime = owner.GetAnimNormalizedTime();
        if (normTime >= 0.2f && normTime <= 0.9f)
        {
            if (distToPlayer <= attackRange + 8.0f)
            {
                currentMode = AIMode::Attack;
                return;
            }
        }

        currentMode = AIMode::CoolingDown;
        return;
    }

    if (currentState == Character::CharacterStateID::Damage1 ||
        currentState == Character::CharacterStateID::Fall ||
        currentState == Character::CharacterStateID::Death)
    {
        currentMode = AIMode::Idle;
        return;
    }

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

    if (distToPlayer <= attackRange)
    {
        currentMode = AIMode::Attack;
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
        keepTypeTimer = 0.4f + (rand() % 40 / 100.0f);

        int roll = rand() % 100;
        if (roll < 40)
        {
            currentKeepType = KeepDistType::Back;
        }
        else if (roll < 65)
        {
            currentKeepType = KeepDistType::StrafeLeft;
        }
        else if (roll < 90)
        {
            currentKeepType = KeepDistType::StrafeRight;
        }
        else
        {
            currentKeepType = KeepDistType::Watch;
        }
    }
}