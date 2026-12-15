#include "Field.h"

void Field::Init(const GameContext& context)
{
	// フィールドの初期化
	modelHandle = MV1LoadModel("Assets/3Dmodel/Field/美術館中庭/美術館中庭.pmx");
	MV1SetupCollInfo(modelHandle, -1, 8, 8, 8); // ★ modelHandle に修正（高速化）
	SkyDome1 = MV1LoadModel("Assets/3Dmodel/Field/Ruin/01_Ruin_Sky.pmx");

	// ★ フィールドモデルのメッシュからXZの最大・最小範囲を自動取得してA*グリッドを構築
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
		// セルサイズ 6.0f、柱との安全マージン半径 4.2f でグリッド生成
		pathfinder.BuildGrid(*this, minX, maxX, minZ, maxZ, 6.0f, 4.2f);
	}
}

void Field::Update(const GameContext& context)
{
	MV1SetPosition(modelHandle, pos);
	MV1SetPosition(SkyDome1, pos);
}

void Field::Draw()
{
	MV1DrawModel(SkyDome1);
	MV1DrawModel(modelHandle);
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
	VECTOR top = VGet(pos.x, pos.y + 15.0f, pos.z);
	VECTOR bottom = VGet(pos.x, pos.y - 5.0f, pos.z);
	MV1_COLL_RESULT_POLY hitPoly = MV1CollCheck_Line(modelHandle, -1, top, bottom);
	if (hitPoly.HitFlag)
	{
		ceilingY = hitPoly.HitPosition.y;
		return true;
	}
	return false;
}

bool Field::IsInsideWall(VECTOR pos) const
{
	return !IsWalkableArea(pos, 3.0f);
}
// 2点間に柱や壁が挟まっていないかをカプセル判定で確認する
bool Field::IsWalkableArea(VECTOR pos, float radius) const
{
	VECTOR checkPos = VGet(pos.x, pos.y + 10.0f, pos.z);
	MV1_COLL_RESULT_POLY_DIM HitData = MV1CollCheck_Sphere(modelHandle, -1, checkPos, radius);
	bool walkable = (HitData.HitNum == 0);
	MV1CollResultPolyDimTerminate(HitData);
	return walkable;
}
// 2点間に柱や壁が挟まっていないかをカプセル判定で確認する
bool Field::CanMoveDirect(VECTOR startPos, VECTOR endPos, float radius) const
{
	// 胴体の高さ(+10.0f)でカプセル判定を行い、2点間に柱や壁が挟まっていないか確認
	VECTOR p1 = VGet(startPos.x, startPos.y + 10.0f, startPos.z);
	VECTOR p2 = VGet(endPos.x, endPos.y + 10.0f, endPos.z);
	MV1_COLL_RESULT_POLY_DIM HitData = MV1CollCheck_Capsule(modelHandle, -1, p1, p2, radius);
	bool canMove = (HitData.HitNum == 0);
	MV1CollResultPolyDimTerminate(HitData);
	return canMove;
}
// 2点間に柱や壁が挟まっていないかをカプセル判定で確認する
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
// Pathfinder クラスを使用して、スタート地点からゴール地点までの経路を探索する
std::vector<VECTOR> Field::FindPath(const VECTOR& startPos, const VECTOR& goalPos) const
{
	return pathfinder.FindPath(*this, startPos, goalPos, 3.5f);
}