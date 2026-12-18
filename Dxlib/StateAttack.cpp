#include "StateAttack.h"
#include "StateIdle.h"
#include "StateRun.h"
#include "Player.h"
#include "Field.h"
#include "InputValidation.h"
#include "IController.h"
#include "AudioManager.h"
#include"Field.h"

StateAttack::StateAttack(int attackIndex, bool isParryAttempt)
    : comboStep(attackIndex)
    , isNextComboRequested(false)
    , stepForwardSpeed(0.0f)
    , isParryAttempt(isParryAttempt)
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
    if (context.player && &character != context.player)
    {
        VECTOR myPos = character.GetPos();
        VECTOR playerPos = context.player->GetPos();
        VECTOR diff = VSub(playerPos, myPos);
        diff.y = 0.0f;

        if (VSize(diff) > 0.001f)
        {
            float targetAngle = atan2f(diff.x, diff.z) + DX_PI_F;
            character.SetAngle(targetAngle);
        }
    }

    // プレイヤーがパリィ攻撃を出したときだけタイマーを設定
    if (isParryAttempt && context.player && &character == context.player)
    {
        context.player->SetParryTimer(0.35f);
    }

    // comboStep に対応するアニメーションを取得して再生
    Character::CharacterStateID animID = character.GetAttackAnimID(comboStep);
    character.SetAnimation(static_cast<int>(animID), false);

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

    // 2. アニメーション終了時にコンボ派生判定
    if (character.GetIsAnimationEnd())
    {
        if (isNextComboRequested && comboStep < character.GetMaxComboSteps())
        {
            character.ChangeState(std::make_unique<StateAttack>(comboStep + 1), context);
        }
        else
        {
            character.ResetComboStep();
            character.ChangeState(std::make_unique<StateIdle>(), context);
        }
    }
	
}

void StateAttack::OnExit(Character& character, const GameContext& context)
{
    character.SetIsMeleeAttacking(false);
    // プレイヤー自身の StateAttack を抜けるときだけタイマーをクリア
    if (context.player && &character == context.player)
    {
        context.player->ClearParryTimer();
    }
}