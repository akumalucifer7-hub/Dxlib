#include "StateRun.h"
#include "StateIdle.h"
#include "StateJump.h"
#include "StateFall.h"
#include "StateAttack.h"
#include "StateDamage.h"
#include "Character.h"
#include "Player.h"
#include "IController.h"
#include "Field.h"
#include "AudioManager.h"

void StateRun::OnEnter(Character& owner, const GameContext& context)
{
    // Runアニメーション再生
    owner.SetAnimation(static_cast<int>(Character::CharacterStateID::Run), true);
    // ステートIDを更新
    owner.SetCurrentStateID(Character::CharacterStateID::Run);
}

void StateRun::Update(Character& owner, const GameContext& context)
{
    const IController* controller = owner.GetController();
    if (!controller) return;

    CommandState cmd = controller->GetCommand(owner, context);

    // 1. ステート遷移判定（優先度順）

    // 被弾判定
    if (cmd.isDamaged)
    {
        owner.ChangeState(std::make_unique<StateDamage>(), context);
        return;
    }

    // 落下判定
    if (!owner.GetIsGround() && owner.GetVelocityY() < 0.0f)
    {
        owner.ChangeState(std::make_unique<StateFall>(), context);
        return;
    }

    // ジャンプ判定
    if (cmd.isJump && owner.GetIsGround())
    {
        owner.ChangeState(std::make_unique<StateJump>(), context);
        return;
    }

    // 攻撃判定
    if (cmd.isAttack)
    {
        owner.ChangeState(std::make_unique<StateAttack>(1, true), context);
        return;
    }

    // 移動入力がなくなったら Idle へ遷移
    float squareLength = cmd.moveX * cmd.moveX + cmd.moveY * cmd.moveY;
    if (squareLength < 0.001f)
    {
        owner.ChangeState(std::make_unique<StateIdle>(), context);
        return;
    }

    // 2. 移動処理
    VECTOR moveVec = VGet(cmd.moveX, 0.0f, cmd.moveY);
    float vecLen = VSize(moveVec);
    if (vecLen > 1.0f)
    {
        // 長さが1を超える場合のみ正規化（AIの 0.5f / 0.7f の減速を活かす）
        moveVec = VScale(moveVec, 1.0f / vecLen);
    }

    // 向きの更新（敵は AIController 側でプレイヤー方向を制御しているため上書きしない）
    if (context.player && &owner == context.player)
    {
        float newAngle = atan2f(moveVec.x, moveVec.z) + DX_PI_F;
        owner.SetAngle(newAngle);
    }

    float moveSpeed = 1.75f;
    VECTOR moveOffset = VScale(moveVec, moveSpeed);

    // フィールドとの壁衝突判定を行って座標を更新
    VECTOR currentPos = owner.GetPos();
    if (context.field)
    {
        VECTOR finalPos = context.field->WallCollision(currentPos, moveOffset);
        currentPos.x = finalPos.x;
        currentPos.z = finalPos.z;
    }
    else
    {
        currentPos = VAdd(currentPos, moveOffset);
    }

    owner.SetPos(currentPos);
    AudioManager::Instance().Play("Run", DX_PLAYTYPE_LOOP);
}

void StateRun::OnExit(Character& owner, const GameContext& context)
{
    AudioManager::Instance().Stop("Run");
}