#pragma once
#include "DxLib.h"
#include <cmath>
#include <algorithm>
#include <vector>
#include "GameObject.h"
#include "Pathfinder.h"
#include "StageConfig.h"

class Field : public GameObject
{
public:
    void Init(const GameContext& context) override;
    void Update(const GameContext& context) override;
    void Draw() override;

    // ステージ設定に応じたフィールドモデルの読み込みとA*グリッド構築
    void LoadStageField(const StageConfig& config);

    bool CheckGround(VECTOR pos, float& groundY) const;
    VECTOR WallCollision(VECTOR currentPos, VECTOR moveVec);
    bool CheckCeiling(VECTOR pos, float& ceilingY) const;
    bool IsInsideWall(VECTOR pos) const;
    bool CheckCameraLine(VECTOR startPos, VECTOR endPos, VECTOR& hitPos) const;

    bool IsWalkableArea(VECTOR pos, float radius) const;
    bool CanMoveDirect(VECTOR startPos, VECTOR endPos, float radius) const;
    std::vector<VECTOR> FindPath(const VECTOR& startPos, const VECTOR& goalPos) const;

private:
    int SkyDome1 = -1;
    Pathfinder pathfinder;
};