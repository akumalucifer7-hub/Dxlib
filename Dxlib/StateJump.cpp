#include "StateJump.h"
#include "StateIdle.h"
#include "Character.h"
#include "StateFall.h"
#include "ICharacterState.h"
#include "IController.h"
#include "Field.h"

void StateJump::OnEnter(Character& character, const GameContext& context)
{
    character.SetAnimation(static_cast<int>(Character::CharacterStateID::Jump), false);
    character.SetVelocityY(9.0f);
    character.SetIsGround(false);

    VECTOR currentPos = character.GetPos();
    currentPos.y += 1.0f;

    // ジャンプ開始直後に低い天井へめり込まないようチェック
    if (context.field)
    {
        float maxFootY = 0.0f;
        if (context.field->CheckCeiling(currentPos, maxFootY) && currentPos.y > maxFootY)
        {
            currentPos.y = maxFootY;
            character.SetVelocityY(0.0f);
        }
    }

    character.SetPos(currentPos);
}

void StateJump::Update(Character& character, const GameContext& context)
{
    // --- 天井衝突判定（上昇中のめり込み防止） ---
    if (context.field && character.GetVelocityY() > 0.0f)
    {
        VECTOR pos = character.GetPos();
        float maxFootY = 0.0f;
        if (context.field->CheckCeiling(pos, maxFootY) && pos.y >= maxFootY)
        {
            pos.y = maxFootY;
            character.SetPos(pos);
            character.SetVelocityY(0.0f);
            character.ChangeState(std::make_unique<StateFall>(), context);
            return;
        }
    }

    // --- 状態遷移判定 ---
    if (character.GetVelocityY() < 0.0f)
    {
        character.ChangeState(std::make_unique<StateFall>(), context);
        return;
    }

    if (character.GetVelocityY() <= 0.0f && character.GetIsGround())
    {
        character.ChangeState(std::make_unique<StateFall>(), context);
        return;
    }

    // --- 空中移動処理 ---
    if (const IController* controller = character.GetController())
    {
        CommandState cmd = controller->GetCommand(character, context);
        float squareLength = cmd.moveX * cmd.moveX + cmd.moveY * cmd.moveY;

        if (squareLength >= 0.001f)
        {
            VECTOR moveVec = VNorm(VGet(cmd.moveX, 0.0f, cmd.moveY));
            character.SetAngle(atan2f(moveVec.x, moveVec.z) + DX_PI_F);

            float moveSpeed = 1.5f;
            VECTOR moveOffset = VScale(moveVec, moveSpeed);

            VECTOR currentPos = character.GetPos();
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

            character.SetPos(currentPos);
        }
    }
}

void StateJump::OnExit(Character& character, const GameContext& context)
{
}