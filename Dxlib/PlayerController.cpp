#include "PlayerController.h"
#include "InputValidation.h"
#include "InputConfig.h"
#include "Character.h"
#include "Camera.h"
#include "GameContext.h"
#include <cmath>

CommandState PlayerController::GetCommand(const Character& owner, const GameContext& context) const
{
    CommandState cmd;
    // UpdateGame から渡された input を優先し、なければシングルトンを使用
    const InputValidation& input = context.input ? *context.input : InputValidation::Instance();
    const auto& config = InputConfig::Instance();

    // 1. 移動入力 (Xbox 左スティック優先 / なければ設定済みキー・ボタン)
    float stickX = 0.0f;
    float stickY = 0.0f;
    input.GetLeftStick(stickX, stickY);

    if (stickX != 0.0f || stickY != 0.0f)
    {
        cmd.moveX = stickX;
        cmd.moveY = stickY;
    }
    else
    {
        if (config.IsActionPressed(GameAction::MoveForward, input))  cmd.moveY += 1.0f;
        if (config.IsActionPressed(GameAction::MoveBackward, input)) cmd.moveY -= 1.0f;
        if (config.IsActionPressed(GameAction::MoveLeft, input))     cmd.moveX -= 1.0f;
        if (config.IsActionPressed(GameAction::MoveRight, input))    cmd.moveX += 1.0f;

        // 斜め入力で速度が √2 倍にならないよう正規化
        float len = std::sqrt(cmd.moveX * cmd.moveX + cmd.moveY * cmd.moveY);
        if (len > 1.0f)
        {
            cmd.moveX /= len;
            cmd.moveY /= len;
        }
    }

    // カメラの向きに合わせてワールド空間の移動ベクトルへ変換
    if ((cmd.moveX != 0.0f || cmd.moveY != 0.0f) && context.camera)
    {
        MATRIX cameraRotMat = MGetRotY(context.camera->GetCameraYaw());
        VECTOR localMoveVec = VGet(cmd.moveX, 0.0f, cmd.moveY);
        VECTOR worldMoveVec = VTransform(localMoveVec, cameraRotMat);

        cmd.moveX = worldMoveVec.x;
        cmd.moveY = worldMoveVec.z;
    }

    // 2. 行動入力（OptionScene / JSON / CSV の設定を反映）
    cmd.isAttack = config.IsActionTrigger(GameAction::Attack, input);
    cmd.isEvade = config.IsActionTrigger(GameAction::Evade, input);
    cmd.isJump = config.IsActionTrigger(GameAction::Jump, input);
    cmd.isSpecial = config.IsActionTrigger(GameAction::Special, input);
    cmd.isGunAttack = config.IsActionTrigger(GameAction::GunAttack, input);

    return cmd;
}