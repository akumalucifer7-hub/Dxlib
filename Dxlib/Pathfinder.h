#pragma once
#include "DxLib.h"
#include <vector>

class Field;

class Pathfinder
{
public:
    Pathfinder() = default;

    // フィールドの3Dモデルから歩行可能グリッドを自動生成する
    void BuildGrid(const Field& field, float minX, float maxX, float minZ, float maxZ, float cellSize = 6.0f, float agentRadius = 4.0f);

    // スタート地点からゴール地点までの経路（ワールド座標リスト）をA*で探索する
    std::vector<VECTOR> FindPath(const Field& field, const VECTOR& startPos, const VECTOR& goalPos, float agentRadius = 3.5f) const;

private:
    struct GridNode
    {
        int x = 0;
        int z = 0;
        bool walkable = false;
        VECTOR worldPos = VGet(0.0f, 0.0f, 0.0f);
    };

    // ワールド座標からグリッドのインデックス(gx, gz)へ変換
    bool WorldToGrid(const VECTOR& pos, int& outX, int& outZ) const;

    // 指定地点から最も近い歩行可能ノードを探す
    bool FindNearestWalkableNode(int centerX, int centerZ, int& outX, int& outZ) const;

    // 経路の無駄な折れ曲がりを直線化する（String Pulling）
    std::vector<VECTOR> SmoothPath(const Field& field, const VECTOR& startPos, const std::vector<VECTOR>& rawPath, float agentRadius) const;

    float originX = 0.0f;
    float originZ = 0.0f;
    float cellSize = 6.0f;
    int gridWidth = 0;
    int gridDepth = 0;

    std::vector<std::vector<GridNode>> grid;
};