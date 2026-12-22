#include "StateAttack.h"
#include "StateIdle.h"
#include "StateRun.h"
#include "Player.h"
#include"Villain.h"
#include"Weapon.h"
#include "Field.h"
#include "InputValidation.h"
#include "IController.h"
#include "AudioManager.h"

StateAttack::StateAttack(int attackIndex, bool isParryAttempt, float cancelNormalizedTime)
    : comboStep(attackIndex)
    , isNextComboRequested(false)
    , stepForwardSpeed(0.0f)
    , isParryAttempt(isParryAttempt)
    , cancelNormalizedTime(cancelNormalizedTime)
{
    AudioManager::Instance().Play("Attack", DX_PLAYTYPE_BACK);
}

void StateAttack::OnEnter(Character& character, const GameContext& context)
{
    character.SetIsMeleeAttacking(true);
    character.SetHasHitTarget(false);

    // キャラクター本体のコンボ段数も同期
    character.SetComboStep(comboStep);

        // 相手への向き直し処理
        if (context.player)
        {
            VECTOR myPos = character.GetPos();
            bool hasTarget = false;
            VECTOR targetPos = VGet(0.0f, 0.0f, 0.0f);

            if (&character != context.player)
            {
                // 敵の場合：プレイヤーを向く
                targetPos = context.player->GetPos();
                hasTarget = true;
            }
            else if (context.enemies)
            {
                // プレイヤーの場合：生存している中で最も近い敵を向く
                float minDistSq = 0.0f;
                for (const auto& enemy : *context.enemies)
                {
                    if (!enemy || enemy->GetIsDead()) continue;

                    VECTOR diff = VSub(enemy->GetPos(), myPos);
                    diff.y = 0.0f;
                    float distSq = VSquareSize(diff);

                    if (!hasTarget || distSq < minDistSq) 
                    {
                        minDistSq = distSq;
                        targetPos = enemy->GetPos();
                        hasTarget = true;
                    }
                }
            }

            if (hasTarget)
            {
                VECTOR diff = VSub(targetPos, myPos);
                diff.y = 0.0f;

                if (VSize(diff) > 0.001f)
                {
                    float targetAngle = atan2f(diff.x, diff.z) + DX_PI_F;
                    character.SetAngle(targetAngle);
                }
            }
        }

    // プレイヤーがパリィ攻撃を出したときだけタイマーを設定
    if (isParryAttempt && context.player && &character == context.player)
    {
        context.player->SetParryTimer(0.35f);
    }

    // comboStep に対応するアニメーションを取得して再生（念のためforceReset=true）
    Character::CharacterStateID animID = character.GetAttackAnimID(comboStep);
	// ステートIDを更新
    character.SetCurrentStateID(animID);
    character.SetAnimation(static_cast<int>(animID), false, true);

    stepForwardSpeed = 2.0f;

    
}

void StateAttack::Update(Character& character, const GameContext& context)
{
    // プレイヤー自身の StateAttack 中だけパリィタイマーを減らす
    if (context.player && &character == context.player)
    {
        float timer = context.player->GetParryTimer();
        if (timer > 0.0f)
        {
            context.player->SetParryTimer(timer - context.deltaTime);
        }
    }

    if (stepForwardSpeed > 0.0f)
    {
        VECTOR pos = character.GetPos();
        float angle = character.GetAngle();
        VECTOR forwardMove = VScale(VGet(-sinf(angle), 0.0f, -cosf(angle)), stepForwardSpeed);

        if (context.field)
        {
            VECTOR nextPos = VAdd(pos, forwardMove);
            VECTOR collidedPos = context.field->WallCollision(pos, forwardMove);
            if (VSquareSize(VSub(nextPos, collidedPos)) > 0.0001f)
            {
                stepForwardSpeed = 0.0f;
            }
            pos = collidedPos;
        }
        else
        {
            pos = VAdd(pos, forwardMove);
        }

        stepForwardSpeed *= 0.85f;
        if (stepForwardSpeed < 0.01f)
        {
            stepForwardSpeed = 0.0f;
        }

        character.SetPos(pos);
    }

    CommandState cmd = character.GetController()->GetCommand(character, context);

    // 1. 攻撃動作中に一度でも入力があれば、先行入力フラグを true で保持（予約）する
    if (cmd.isAttack)
    {
        isNextComboRequested = true;
    }

    // 2. キャンセル可能タイミングに達しており、先行入力があれば即座に次の段へ移行
    if (isNextComboRequested &&
        character.GetAnimNormalizedTime() >= cancelNormalizedTime &&
        comboStep < character.GetMaxComboSteps())
    {
        character.ChangeState(std::make_unique<StateAttack>(comboStep + 1), context);
        return;
    }

    // 3. キャンセルせずアニメーションが終了したら Idle へ戻る
    if (character.GetIsAnimationEnd())
    {
        character.ResetComboStep();
        character.ChangeState(std::make_unique<StateIdle>(), context);
    }

    if (context.player && &character == context.player)
    {
        float normTime = character.GetAnimNormalizedTime();
        bool swingActive = (normTime >= 0.15f && normTime <= 0.75f);
        context.player->GetSword().SetTrailActive(swingActive);
    }
}

void StateAttack::OnExit(Character& character, const GameContext& context)
{
    character.SetIsMeleeAttacking(false);

    if (context.player && &character == context.player)
    {
        context.player->GetSword().SetTrailActive(false);
        context.player->ClearParryTimer();
    }
}