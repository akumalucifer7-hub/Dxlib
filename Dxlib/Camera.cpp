#include "Camera.h"
#include "InputConfig.h"

void Camera::initCamera(int SCREENWIDTH, int SCREENHEIGHT)
{
    cameraYaw = 0.0f;
    cameraPitch = 0.3f;
    mouseX = SCREENWIDTH / 2;
    mouseY = SCREENHEIGHT / 2;
    SetMousePoint(mouseX, mouseY);
}

void Camera::updateCamera(int SCREENWIDTH, int SCREENHEIGHT, VECTOR pos, Field& field, InputValidation& input)
{
    SetMouseDispFlag(FALSE);

    const auto& config = InputConfig::Instance();
    const CameraSettings& camCfg = config.GetCameraSettings();
    const float signX = camCfg.invertX ? -1.0f : 1.0f;
    const float signY = camCfg.invertY ? -1.0f : 1.0f;

    // 1. Xbox 右スティックからの入力（感度・デッドゾーン・反転を反映）
    float rx = 0.0f;
    float ry = 0.0f;
    input.GetRightStick(rx, ry, camCfg.stickDeadzone);
    cameraYaw += rx * camCfg.stickSensitivity * signX;
    cameraPitch += ry * camCfg.stickSensitivity * signY;

    // 2. キーボード / 割り当てボタンからのカメラ回転（JSON / CSV / OptionScene で設定可能）
    float keyX = 0.0f;
    float keyY = 0.0f;
    if (config.IsActionPressed(GameAction::CameraRight, input)) keyX += 1.0f;
    if (config.IsActionPressed(GameAction::CameraLeft, input))  keyX -= 1.0f;
    if (config.IsActionPressed(GameAction::CameraUp, input))    keyY += 1.0f;
    if (config.IsActionPressed(GameAction::CameraDown, input))  keyY -= 1.0f;
    if (keyX != 0.0f || keyY != 0.0f)
    {
        cameraYaw += keyX * camCfg.keySensitivity * signX;
        cameraPitch += keyY * camCfg.keySensitivity * signY;
    }

    // 3. マウスからの入力（感度・反転を反映）
    input.GetMousePosition(mouseX, mouseY);
    const int centerX = SCREENWIDTH / 2;
    const int centerY = SCREENHEIGHT / 2;
    const float deltaYaw = (mouseX - centerX) * camCfg.mouseSensitivity * signX;
    const float deltaPitch = (mouseY - centerY) * camCfg.mouseSensitivity * signY;

    SetMousePoint(centerX, centerY);
    cameraYaw += deltaYaw;
    cameraPitch += deltaPitch;

    // ピッチ角の制限
    cameraPitch = (std::max)(-1.0f, (std::min)(1.0f, cameraPitch));

    TargetPos = VAdd(pos, VGet(0.0f, 10.0f, 0.0f));
    VECTOR IdealCameraPos;
    IdealCameraPos.x = pos.x - cosf(cameraPitch) * sinf(cameraYaw) * cameraDistance;
    IdealCameraPos.y = pos.y + sinf(cameraPitch) * cameraDistance + 15.0f;
    IdealCameraPos.z = pos.z - cosf(cameraPitch) * cosf(cameraYaw) * cameraDistance;

    VECTOR hitPos;
    if (field.CheckCameraLine(TargetPos, IdealCameraPos, hitPos))
    {
        VECTOR targetToHit = VSub(hitPos, TargetPos);
        float hitDist = VSize(targetToHit);
        float offset = 1.0f;
        if (hitDist < offset)
        {
            offset = hitDist * 0.5f;
        }
        VECTOR toTarget = VNorm(VSub(TargetPos, IdealCameraPos));
        CameraPos = VAdd(hitPos, VScale(toTarget, offset));
        float currentDist = VSize(VSub(CameraPos, TargetPos));
        float minDist = 10.0f;

        if (currentDist < minDist)
        {
            CameraPos.y += (minDist - currentDist);
        }
    }
    else
    {
        CameraPos = IdealCameraPos;
    }

    SetCameraPositionAndTarget_UpVecY(CameraPos, TargetPos);
    SetCameraNearFar(2.0f, 1000.0f);
}

float Camera::GetCameraYaw()
{
    return cameraYaw;
}