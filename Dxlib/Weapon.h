#pragma once
#include "DxLib.h"
#include <cmath>
#include <deque>
#include <vector>

class Weapon
{
public:
    // 武器モデルで「持ち手から刃先へ向かう」ローカル軸
    enum class BladeAxis
    {
        PlusY,
        MinusY,
        PlusZ,
        MinusZ,
        PlusX,
        MinusX
    };

    void InitWeapon(const TCHAR* ModelSource, const TCHAR* HandleFrame);
    void SetShapes(const TCHAR* Shapename, float ShapeRate);
    void AttachWeapon(int playerModelHandle, const char* FrameName,
        float offsetX, float offsetY, float offsetZ,
        float rotX, float rotY, float rotZ);
    void DrawWeapon();

    // --- 斬撃の軌跡（トレイル）API ---
    void SetTrailConfig(BladeAxis axis, float startOffset, float endOffset, float duration = 0.18f);
    void SetTrailActive(bool active);
    void ClearTrail();
    void UpdateTrail(float deltaTime);   // ※必ず AttachWeapon() の後に呼ぶ
    void DrawTrail() const;
    void DrawTrailDebugPoints() const;   // 位置合わせ確認用

    // 持ち手から刀身方向へずらした軌跡の根元・先端のワールド座標を取得
    bool GetBladeWorldSegment(VECTOR& outRoot, VECTOR& outTip) const;

    int GetModelHandle() const { return weaponModel1; }
    VECTOR GetPos() const { return WEAPON01pos; }
    VECTOR GetMuzzleForwardVector(float playerAngle) const;

    // 銃口のワールド行列を取得
    MATRIX GetMuzzleWorldMatrix() const
    {
        if (weaponModel1 == -1 || MuzzleBoneIndex == -1) return MGetIdent();
        return MV1GetFrameLocalWorldMatrix(weaponModel1, MuzzleBoneIndex);
    }

    // 銃口のワールド座標を取得
    VECTOR GetMuzzlePosition() const
    {
        MATRIX mat = GetMuzzleWorldMatrix();
        return VGet(mat.m[3][0], mat.m[3][1], mat.m[3][2]);
    }

    // 銃口の正面方向ベクトル（正規化済み）を取得
    VECTOR GetMuzzleForward() const
    {
        MATRIX mat = GetMuzzleWorldMatrix();
        VECTOR dir = VGet(mat.m[2][0], mat.m[2][1], mat.m[2][2]);
        return VNorm(dir);
    }

private:
    struct TrailPoint
    {
        VECTOR root;
        VECTOR tip;
        float life;
        int strokeId;
    };

    int weaponModel1 = -1;
    VECTOR WEAPON01pos{};
    int handBoneIndex = -1;
    int gripBoneIndex = -1;   // ★追加：武器側の持ち手ボーンインデックス
    int MuzzleBoneIndex = -1;
    int shapeIndex = -1;
    MATRIX WeaponGripInvMat = MGetIdent();

    // 軌跡設定・履歴
    BladeAxis bladeAxis = BladeAxis::PlusY;
    float trailStartOffset = 1.5f;  // 持ち手から軌跡の根元までの距離（10cm以上に相当する値へ調整）
    float trailEndOffset = 10.0f;   // 持ち手から刃先までの距離
    float trailDuration = 0.18f;    // 軌跡が消えるまでの秒数
    bool isTrailActive = false;
    int currentStrokeId = 0;
    std::deque<TrailPoint> trailPoints;

    MATRIX cachedGripWorldMat = MGetIdent();
    bool hasCachedGripWorldMat = false;
};