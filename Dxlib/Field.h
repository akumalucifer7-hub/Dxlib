#pragma once
#include "DxLib.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include "GameObject.h"
#include "Pathfinder.h" // ★追加

class Field : public GameObject
{
public:
	void Init(const GameContext& context) override;
	void Update(const GameContext& context) override;
	void Draw() override;

	// const を付与して Pathfinder / AIController から安全に呼べるようにする
	bool CheckGround(VECTOR pos, float& groundY) const;
	VECTOR WallCollision(VECTOR currentPos, VECTOR moveVec);
	bool CheckCeiling(VECTOR pos, float& ceilingY) const;
	bool IsInsideWall(VECTOR pos) const;
	bool CheckCameraLine(VECTOR startPos, VECTOR endPos, VECTOR& hitPos) const;

	//追加：経路探索・障害物判定用メソッド
	// これらのメソッドは Pathfinder クラスを利用して、経路探索や障害物判定を行う
	// これにより、AIController や他のクラスからも安全に呼び出せるようになります
	bool IsWalkableArea(VECTOR pos, float radius) const;
	bool CanMoveDirect(VECTOR startPos, VECTOR endPos, float radius) const;
	std::vector<VECTOR> FindPath(const VECTOR& startPos, const VECTOR& goalPos) const;

private:
	int SkyDome1 = -1;
	Pathfinder pathfinder; // ★追加
};