#include "Weapon.h"
#include <algorithm>

void Weapon::InitWeapon(const TCHAR* ModelSource, const TCHAR* HandleFrame)
{
    weaponModel1 = MV1LoadModel(ModelSource);
    gripBoneIndex = MV1SearchFrame(weaponModel1, HandleFrame);
    if (gripBoneIndex != -1)
    {
        MATRIX ItemGripMat = MV1GetFrameLocalWorldMatrix(weaponModel1, gripBoneIndex);
        WeaponGripInvMat = MInverse(ItemGripMat);
    }
    else
    {
        WeaponGripInvMat = MGetIdent();
    }
    MuzzleBoneIndex = MV1SearchFrame(weaponModel1, "銃口");
    trailPoints.clear();
    cachedGripWorldMat = MGetIdent();
    hasCachedGripWorldMat = false;
}

void Weapon::SetShapes(const TCHAR* Shapename, float ShapeRate)
{
    shapeIndex = MV1SearchShape(weaponModel1, Shapename);
    if (shapeIndex != -1)
    {
        MV1SetShapeRate(weaponModel1, shapeIndex, ShapeRate);
    }
}

void Weapon::AttachWeapon(int playerModelHandle, const char* FrameName,
    float offsetX, float offsetY, float offsetZ,
    float rotX, float rotY, float rotZ)
{
    handBoneIndex = MV1SearchFrame(playerModelHandle, FrameName);
    if (handBoneIndex == -1)
    {
        hasCachedGripWorldMat = false;
        return;
    }

    MATRIX boneMat = MV1GetFrameLocalWorldMatrix(playerModelHandle, handBoneIndex);
    MATRIX translateMat = MGetTranslate(VGet(offsetX, offsetY, offsetZ));

    MATRIX rotMatX = MGetRotX(rotX * DX_PI_F / 180.0f);
    MATRIX rotMatY = MGetRotY(rotY * DX_PI_F / 180.0f);
    MATRIX rotMatZ = MGetRotZ(rotZ * DX_PI_F / 180.0f);

    // 回転・オフセット・キャラのボーン行列を合成（＝持ち手ボーンのワールド行列）
    MATRIX attachMat = rotMatZ;
    attachMat = MMult(attachMat, rotMatX);
    attachMat = MMult(attachMat, rotMatY);
    attachMat = MMult(attachMat, translateMat);
    attachMat = MMult(attachMat, boneMat);

    // 武器モデルに反映
    MATRIX finalMat = MMult(WeaponGripInvMat, attachMat);
    MV1SetMatrix(weaponModel1, finalMat);

    // MV1GetFrameLocalWorldMatrix の未反映・原点戻りを避けるため直接保持する
    cachedGripWorldMat = attachMat;
    hasCachedGripWorldMat = true;
}

void Weapon::DrawWeapon()
{
    if (weaponModel1 != -1)
    {
        MV1DrawModel(weaponModel1);
    }
}

void Weapon::SetTrailConfig(BladeAxis axis, float startOffset, float endOffset, float duration)
{
    bladeAxis = axis;
    trailStartOffset = startOffset;
    trailEndOffset = endOffset;
    trailDuration = (std::max)(0.01f, duration);
}

void Weapon::SetTrailActive(bool active)
{
    if (active && !isTrailActive)
    {
        // 新しい一振りの開始としてIDを進め、前の残像と直線で繋がるのを防ぐ
        ++currentStrokeId;
    }
    isTrailActive = active;
}

void Weapon::ClearTrail()
{
    trailPoints.clear();
}

bool Weapon::GetBladeWorldSegment(VECTOR& outRoot, VECTOR& outTip) const
{
    if (weaponModel1 == -1 || !hasCachedGripWorldMat)
    {
        return false;
    }

    const MATRIX& gripMat = cachedGripWorldMat;
    VECTOR gripPos = VGet(gripMat.m[3][0], gripMat.m[3][1], gripMat.m[3][2]);

    VECTOR axisDir{};
    switch (bladeAxis)
    {
    case BladeAxis::PlusX:  axisDir = VGet(gripMat.m[0][0], gripMat.m[0][1], gripMat.m[0][2]); break;
    case BladeAxis::MinusX: axisDir = VGet(-gripMat.m[0][0], -gripMat.m[0][1], -gripMat.m[0][2]); break;
    case BladeAxis::PlusY:  axisDir = VGet(gripMat.m[1][0], gripMat.m[1][1], gripMat.m[1][2]); break;
    case BladeAxis::MinusY: axisDir = VGet(-gripMat.m[1][0], -gripMat.m[1][1], -gripMat.m[1][2]); break;
    case BladeAxis::PlusZ:  axisDir = VGet(gripMat.m[2][0], gripMat.m[2][1], gripMat.m[2][2]); break;
    case BladeAxis::MinusZ: axisDir = VGet(-gripMat.m[2][0], -gripMat.m[2][1], -gripMat.m[2][2]); break;
    }

    if (VSize(axisDir) < 0.001f)
    {
        return false;
    }
    axisDir = VNorm(axisDir);

    outRoot = VAdd(gripPos, VScale(axisDir, trailStartOffset));
    outTip = VAdd(gripPos, VScale(axisDir, trailEndOffset));
    return true;
}

void Weapon::UpdateTrail(float deltaTime)
{
    // 既存ポイントの寿命を減らし、期限切れを削除
    for (auto& pt : trailPoints)
    {
        pt.life -= deltaTime;
    }
    while (!trailPoints.empty() && trailPoints.back().life <= 0.0f)
    {
        trailPoints.pop_back();
    }

    if (!isTrailActive)
    {
        return;
    }

    VECTOR root{}, tip{};
    if (!GetBladeWorldSegment(root, tip))
    {
        return;
    }

    bool shouldAdd = trailPoints.empty() || trailPoints.front().strokeId != currentStrokeId;
    if (!shouldAdd)
    {
        float tipMoveSq = VSquareSize(VSub(tip, trailPoints.front().tip));
        shouldAdd = (tipMoveSq > 0.01f);
    }

    if (shouldAdd)
    {
        trailPoints.push_front({ root, tip, trailDuration, currentStrokeId });
        constexpr size_t kMaxPoints = 32;
        if (trailPoints.size() > kMaxPoints)
        {
            trailPoints.pop_back();
        }
    }
}

void Weapon::DrawTrail() const
{
    if (trailPoints.size() < 2)
    {
        return;
    }

    std::vector<VERTEX3D> verts;
    verts.reserve((trailPoints.size() - 1) * 12);

    const float invDuration = 1.0f / (std::max)(0.001f, trailDuration);
    const VECTOR dummyNorm = VGet(0.0f, 1.0f, 0.0f);
    const COLOR_U8 zeroSpc = GetColorU8(0, 0, 0, 0);

    auto makeVertex = [&](const VECTOR& pos, unsigned char alpha) -> VERTEX3D
        {
            VERTEX3D v{};
            v.pos = pos;
            v.norm = dummyNorm;
            v.dif = GetColorU8(200, 235, 255, alpha); // 軌跡の色（白?水色）
            v.spc = zeroSpc;
            return v;
        };

    for (size_t i = 0; i + 1 < trailPoints.size(); ++i)
    {
        const TrailPoint& p0 = trailPoints[i];
        const TrailPoint& p1 = trailPoints[i + 1];

        // 別の振り（strokeId違い）とは結ばない
        if (p0.strokeId != p1.strokeId)
        {
            continue;
        }

        const float ratio0 = (std::max)(0.0f, (std::min)(1.0f, p0.life * invDuration));
        const float ratio1 = (std::max)(0.0f, (std::min)(1.0f, p1.life * invDuration));

        // 刃先側は明るく、根元側はやや薄くフェードさせる
        const unsigned char a0Tip = static_cast<unsigned char>(ratio0 * 220.0f);
        const unsigned char a0Root = static_cast<unsigned char>(ratio0 * 70.0f);
        const unsigned char a1Tip = static_cast<unsigned char>(ratio1 * 220.0f);
        const unsigned char a1Root = static_cast<unsigned char>(ratio1 * 70.0f);

        const VERTEX3D vr0 = makeVertex(p0.root, a0Root);
        const VERTEX3D vt0 = makeVertex(p0.tip, a0Tip);
        const VERTEX3D vr1 = makeVertex(p1.root, a1Root);
        const VERTEX3D vt1 = makeVertex(p1.tip, a1Tip);

        // 表面（2三角形）
        verts.push_back(vr0); verts.push_back(vt0); verts.push_back(vr1);
        verts.push_back(vt0); verts.push_back(vt1); verts.push_back(vr1);

        // 裏面（どの角度から見ても消えないように逆巻きも追加）
        verts.push_back(vr0); verts.push_back(vr1); verts.push_back(vt0);
        verts.push_back(vt0); verts.push_back(vr1); verts.push_back(vt1);
    }

    if (verts.empty())
    {
        return;
    }

    SetUseLighting(FALSE);
    SetWriteZBuffer3D(FALSE);
    SetDrawBlendMode(DX_BLENDMODE_ADD, 255);

    DrawPolygon3D(verts.data(), static_cast<int>(verts.size() / 3), DX_NONE_GRAPH, TRUE);

    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    SetWriteZBuffer3D(TRUE);
    SetUseLighting(TRUE);
}

void Weapon::DrawTrailDebugPoints() const
{
    VECTOR root{}, tip{};
    if (GetBladeWorldSegment(root, tip))
    {
        DrawSphere3D(root, 0.5f, 8, GetColor(0, 255, 0), GetColor(0, 255, 0), TRUE); // 緑＝開始点
        DrawSphere3D(tip, 0.5f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), TRUE); // 赤＝先端点
        DrawLine3D(root, tip, GetColor(255, 255, 0));
    }

    DrawFormatString(10, 525, GetColor(180, 255, 180),
        "handIdx:%d gripIdx:%d root:(%.1f, %.1f, %.1f)",
        handBoneIndex, gripBoneIndex, root.x, root.y, root.z);
}

VECTOR Weapon::GetMuzzleForwardVector(float playerAngle) const
{
    if (weaponModel1 == -1 || MuzzleBoneIndex == -1)
    {
        return VNorm(VGet(sinf(playerAngle), 0.0f, cosf(playerAngle)));
    }

    MATRIX muzzleMat = MV1GetFrameLocalWorldMatrix(weaponModel1, MuzzleBoneIndex);
    VECTOR dir = VGet(muzzleMat.m[2][0], muzzleMat.m[2][1], muzzleMat.m[2][2]);
    dir.y = 0.0f;

    VECTOR playerForward = VGet(sinf(playerAngle), 0.0f, cosf(playerAngle));
    if (VDot(dir, playerForward) < 0.0f)
    {
        dir = VScale(dir, -1.0f);
    }

    if (VSize(dir) < 0.001f)
    {
        dir = playerForward;
    }

    return VNorm(dir);
}