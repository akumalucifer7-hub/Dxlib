#include "Field.h"

void Field::Init(const GameContext& context)
{
    // LoadStageFieldが未呼び出しの場合のみデフォルトステージをロード
    if (modelHandle == -1)
    {
        LoadStageField(GetStageConfig(StageID::NormalStage));
    }
}

void Field::LoadStageField(const StageConfig& config)
{
    if (modelHandle != -1)
    {
        MV1DeleteModel(modelHandle);
        modelHandle = -1;
    }
    if (SkyDome1 != -1)
    {
        MV1DeleteModel(SkyDome1);
        SkyDome1 = -1;
    }

    modelHandle = MV1LoadModel(config.fieldModelPath.c_str());
    if (modelHandle != -1)
    {
        MV1SetupCollInfo(modelHandle, -1, 8, 8, 8);
    }

    SkyDome1 = MV1LoadModel(config.skyModelPath.c_str());

    // フィールドモデルのメッシュからXZ範囲を自動取得してA*グリッドを再構築
    if (modelHandle != -1)
    {
        float minX = 1e9f, maxX = -1e9f;
        float minZ = 1e9f, maxZ = -1e9f;
        int meshNum = MV1GetMeshNum(modelHandle);
        for (int i = 0; i < meshNum; ++i)
        {
            VECTOR meshMin = MV1GetMeshMinPosition(modelHandle, i);
            VECTOR meshMax = MV1GetMeshMaxPosition(modelHandle, i);
            minX = (std::min)(minX, meshMin.x);
            maxX = (std::max)(maxX, meshMax.x);
            minZ = (std::min)(minZ, meshMin.z);
            maxZ = (std::max)(maxZ, meshMax.z);
        }

        if (meshNum > 0)
        {
            pathfinder.BuildGrid(*this, minX, maxX, minZ, maxZ, 6.0f, 4.2f);
        }
    }
}

void Field::Update(const GameContext& context)
{
    MV1SetPosition(modelHandle, pos);
    MV1SetPosition(SkyDome1, pos);
}

void Field::Draw()
{
    if (SkyDome1 != -1) MV1DrawModel(SkyDome1);
    if (modelHandle != -1) MV1DrawModel(modelHandle);
}

bool Field::CheckGround(VECTOR pos, float& groundY) const
{
    VECTOR top = VGet(pos.x, pos.y + 15.0f, pos.z);
    VECTOR bottom = VGet(pos.x, pos.y - 5.0f, pos.z);
    MV1_COLL_RESULT_POLY hitPoly = MV1CollCheck_Line(modelHandle, -1, top, bottom);
    if (hitPoly.HitFlag)
    {
        groundY = hitPoly.HitPosition.y;
        return true;
    }
    return false;
}

VECTOR Field::WallCollision(VECTOR currentPos, VECTOR moveVec)
{
    float playerRadius = 3.0f;
    float checkOffsetY = 10.0f;

    VECTOR nextPos = VAdd(currentPos, moveVec);
    VECTOR checkPos = VGet(nextPos.x, nextPos.y + checkOffsetY, nextPos.z);

    MV1_COLL_RESULT_POLY_DIM HitData = MV1CollCheck_Sphere(modelHandle, -1, checkPos, playerRadius);

    if (HitData.HitNum > 0)
    {
        for (int i = 0; i < HitData.HitNum; i++)
        {
            VECTOR normal = HitData.Dim[i].Normal;
            normal.y = 0.0f;

            if (VSquareSize(normal) > 0.0001f)
            {
                normal = VNorm(normal);
                float dot = VDot(moveVec, normal);

                if (dot < 0.0f)
                {
                    VECTOR slideVec = VSub(moveVec, VScale(normal, dot));
                    moveVec = slideVec;
                    nextPos = VAdd(currentPos, moveVec);
                }
            }
        }
    }
    MV1CollResultPolyDimTerminate(HitData);

    return nextPos;
}

bool Field::CheckCeiling(VECTOR pos, float& ceilingY) const
{
    // 胴体付近から頭頂少し上（キャラの身長に合わせて調整）へ上向きに判定
    const float headHeight = 18.0f;
    VECTOR bottom = VGet(pos.x, pos.y + 5.0f, pos.z);
    VECTOR top = VGet(pos.x, pos.y + headHeight, pos.z);

    MV1_COLL_RESULT_POLY hitPoly = MV1CollCheck_Line(modelHandle, -1, bottom, top);
    if (hitPoly.HitFlag)
    {
        // 天井ポリゴンの法線が下向き（Normal.y < 0）か確認すると壁誤爆を防げる
        if (hitPoly.Normal.y < -0.1f)
        {
            ceilingY = hitPoly.HitPosition.y - headHeight;
            return true;
        }
    }
    return false;
}

bool Field::IsInsideWall(VECTOR pos) const
{
    return !IsWalkableArea(pos, 3.0f);
}

bool Field::IsWalkableArea(VECTOR pos, float radius) const
{
    VECTOR checkPos = VGet(pos.x, pos.y + 10.0f, pos.z);
    MV1_COLL_RESULT_POLY_DIM HitData = MV1CollCheck_Sphere(modelHandle, -1, checkPos, radius);
    bool walkable = (HitData.HitNum == 0);
    MV1CollResultPolyDimTerminate(HitData);
    return walkable;
}

bool Field::CanMoveDirect(VECTOR startPos, VECTOR endPos, float radius) const
{
    VECTOR p1 = VGet(startPos.x, startPos.y + 10.0f, startPos.z);
    VECTOR p2 = VGet(endPos.x, endPos.y + 10.0f, endPos.z);
    MV1_COLL_RESULT_POLY_DIM HitData = MV1CollCheck_Capsule(modelHandle, -1, p1, p2, radius);
    bool canMove = (HitData.HitNum == 0);
    MV1CollResultPolyDimTerminate(HitData);
    return canMove;
}

bool Field::CheckCameraLine(VECTOR startPos, VECTOR endPos, VECTOR& hitPos) const
{
    MV1_COLL_RESULT_POLY hitPoly = MV1CollCheck_Line(modelHandle, -1, startPos, endPos);
    if (hitPoly.HitFlag)
    {
        hitPos = hitPoly.HitPosition;
        return true;
    }
    return false;
}

std::vector<VECTOR> Field::FindPath(const VECTOR& startPos, const VECTOR& goalPos) const
{
    return pathfinder.FindPath(*this, startPos, goalPos, 3.5f);
}