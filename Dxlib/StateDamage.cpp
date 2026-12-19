#include "StateDamage.h"
#include "StateIdle.h"
#include "Character.h"
#include "AudioManager.h"
#include "Player.h"
#include "GameContext.h"
#include "Field.h"
#include "Villain.h"

void StateDamage::OnEnter(Character& owner, const GameContext& context)
{
    // 1. 攻撃動作などを中断
    owner.SetIsMeleeAttacking(false);
    owner.SetHasHitTarget(false);

    owner.SetCurrentStateID(Character::CharacterStateID::Damage1); 
    // 2. 被弾アニメーションを強制的に0フレーム目から再生し直す
    owner.SetAnimation(static_cast<int>(Character::CharacterStateID::Damage1), false, true);
    AudioManager::Instance().Play("Hit", DX_PLAYTYPE_BACK);
}

void StateDamage::Update(Character& owner, const GameContext& context)
{
    // 0. 被弾中に再度ダメージを受けた場合、新しい StateDamage へ遷移（OnEnter を再実行）
    if (const IController* controller = owner.GetController())
    {
        CommandState cmd = controller->GetCommand(owner, context);
        if (cmd.isDamaged)
        {
            owner.ChangeState(std::make_unique<StateDamage>(), context);
            return;
        }
    }

    // 1. ノックバック移動（後ろ方向に減速しながら移動）
    if (knockbackSpeed > 0.0f)
    {
        MATRIX rotMat = MGetRotY(owner.GetAngle());
        VECTOR forwardVec = VTransform(VGet(0.0f, 0.0f, -1.0f), rotMat);
        VECTOR backwardVec = VScale(forwardVec, -1.0f);

        VECTOR totalMove = VScale(backwardVec, knockbackSpeed * context.deltaTime);
        VECTOR currentPos = owner.GetPos();

        if (context.field)
        {
            float totalDist = VSize(totalMove);
            const float maxStepDist = 1.0f;
            int steps = (totalDist > 0.0f) ? static_cast<int>(std::ceil(totalDist / maxStepDist)) : 1;
            VECTOR stepMove = VScale(totalMove, 1.0f / static_cast<float>(steps));

            bool hitWall = false;
            for (int i = 0; i < steps; ++i)
            {
                VECTOR expectedPos = VAdd(currentPos, stepMove);
                VECTOR safePos = context.field->WallCollision(currentPos, stepMove);
                if (VSquareSize(VSub(expectedPos, safePos)) > 0.0001f)
                {
                    hitWall = true;
                }
                currentPos = safePos;
            }

            owner.SetPos(currentPos);
            if (hitWall)
            {
                knockbackSpeed = 0.0f;
            }
        }
        else
        {
            owner.SetPos(VAdd(currentPos, totalMove));
        }

        // 徐々に減速
        knockbackSpeed -= 500.0f * context.deltaTime;
        if (knockbackSpeed < 0.0f) knockbackSpeed = 0.0f;
    }

    // 2. 硬直タイマーを減算
    stunTimer -= context.deltaTime;

    // 3. 被弾アニメーションが終了し、かつ硬直時間も終わったら Idle へ戻す
    if (owner.GetIsAnimationEnd() && stunTimer <= 0.0f)
    {
        owner.ChangeState(std::make_unique<StateIdle>(), context);
    }
}

void StateDamage::OnExit(Character& owner, const GameContext& context)
{
    // 被弾ステートを抜けたタイミングで無敵を解除
    owner.SetIsInvincible(false);
}