#include "Pathfinder.h"
#include "Field.h"
#include <queue>
#include <cmath>
#include <algorithm>
//概要
//Pathfinder クラスは、ゲーム内のキャラクターが障害物を避けながら目的地まで移動するための経路探索を行うクラスである。A*アルゴリズムを使用して、フィールド上の歩行可能なマスを探索し、最適な経路を見つける。
namespace
{
	// A*アルゴリズムの探索ノードを表す構造体
    struct AStarRecord
    {
        int x = 0;
        int z = 0;
        float gCost = 0.0f; // スタートからの実コスト
        float hCost = 0.0f; // ゴールまでの推定コスト
        int parentX = -1;
        int parentZ = -1;

        float fCost() const { return gCost + hCost; }
    };
	// A*アルゴリズムのオープンリスト用の比較関数
    struct OpenNode
    {
        int x;
        int z;
        float fCost;
        bool operator>(const OpenNode& other) const { return fCost > other.fCost; }
    };
    // 8方向移動のヒューリスティック関数（オクタイル距離）
	// 斜め移動のコストを1.41421356（√2）とし、直線移動のコストを1.0とする
    float CalcHeuristic(int x1, int z1, int x2, int z2)
    {
        int dx = std::abs(x1 - x2);
        int dz = std::abs(z1 - z2);
        int minD = (std::min)(dx, dz);
        int maxD = (std::max)(dx, dz);
        return 1.41421356f * minD + 1.0f * (maxD - minD);
    }
}
// Pathfinder クラスの実装
// フィールド上の歩行可能なマスをグリッドとして構築する
void Pathfinder::BuildGrid(const Field& field, float minX, float maxX, float minZ, float maxZ, float inCellSize, float agentRadius)
{
	// グリッドのサイズと原点を設定
    cellSize = inCellSize;
    originX = minX;
    originZ = minZ;
	// グリッドの幅と奥行きを計算
    gridWidth = static_cast<int>((maxX - minX) / cellSize) + 1;
    gridDepth = static_cast<int>((maxZ - minZ) / cellSize) + 1;

    grid.assign(gridDepth, std::vector<GridNode>(gridWidth));
	// 各グリッドセルの歩行可能性を判定
    for (int z = 0; z < gridDepth; ++z)
    {
        for (int x = 0; x < gridWidth; ++x)
        {
            GridNode& node = grid[z][x];
            node.x = x;
            node.z = z;

            float wx = originX + (x + 0.5f) * cellSize;
            float wz = originZ + (z + 0.5f) * cellSize;
            VECTOR checkPos = VGet(wx, 5.0f, wz);

            float groundY = 0.0f;
            // 1. 床が存在するかチェック
            if (field.CheckGround(checkPos, groundY))
            {
                VECTOR groundPos = VGet(wx, groundY, wz);
                // 2. 柱や壁にキャラクター半径分めり込まないかチェック
                if (!field.IsWalkableArea(groundPos, agentRadius))
                {
                    node.walkable = false;
                }
                else
                {
                    node.walkable = true;
                    node.worldPos = groundPos;
                }
            }
            else
            {
                node.walkable = false;
            }
        }
    }
}
// グリッド座標からワールド座標に変換する
// グリッドの中心位置を返す
bool Pathfinder::WorldToGrid(const VECTOR& pos, int& outX, int& outZ) const
{
    if (gridWidth <= 0 || gridDepth <= 0) return false;

    outX = static_cast<int>((pos.x - originX) / cellSize);
    outZ = static_cast<int>((pos.z - originZ) / cellSize);

    outX = (std::max)(0, (std::min)(outX, gridWidth - 1));
    outZ = (std::max)(0, (std::min)(outZ, gridDepth - 1));
    return true;
}
// グリッド座標からワールド座標に変換する
bool Pathfinder::FindNearestWalkableNode(int centerX, int centerZ, int& outX, int& outZ) const
{
    if (grid[centerZ][centerX].walkable)
    {
        outX = centerX;
        outZ = centerZ;
        return true;
    }

    // 周囲を同心円状に探索して最寄りの歩行可能マスを見つける
    for (int radius = 1; radius <= 6; ++radius)
    {
        float bestDistSq = 1e9f;
        bool found = false;

        for (int dz = -radius; dz <= radius; ++dz)
        {
            for (int dx = -radius; dx <= radius; ++dx)
            {
                int nx = centerX + dx;
                int nz = centerZ + dz;
                if (nx < 0 || nx >= gridWidth || nz < 0 || nz >= gridDepth) continue;

                if (grid[nz][nx].walkable)
                {
                    float distSq = static_cast<float>(dx * dx + dz * dz);
                    if (distSq < bestDistSq)
                    {
                        bestDistSq = distSq;
                        outX = nx;
                        outZ = nz;
                        found = true;
                    }
                }
            }
        }
        if (found) return true;
    }
    return false;
}

std::vector<VECTOR> Pathfinder::FindPath(const Field& field, const VECTOR& startPos, const VECTOR& goalPos, float agentRadius) const
{
    std::vector<VECTOR> resultPath;

    // そもそも障害物がなく直線で移動できる場合はA*を省略して即ゴールを返す
    if (field.CanMoveDirect(startPos, goalPos, agentRadius))
    {
        resultPath.push_back(goalPos);
        return resultPath;
    }

    int startX, startZ, goalX, goalZ;
    if (!WorldToGrid(startPos, startX, startZ) || !WorldToGrid(goalPos, goalX, goalZ))
    {
        resultPath.push_back(goalPos);
        return resultPath;
    }

    if (!FindNearestWalkableNode(startX, startZ, startX, startZ) ||
        !FindNearestWalkableNode(goalX, goalZ, goalX, goalZ))
    {
        resultPath.push_back(goalPos);
        return resultPath;
    }

    // A* 探索用テーブル初期化
    std::vector<std::vector<AStarRecord>> records(gridDepth, std::vector<AStarRecord>(gridWidth));
    std::vector<std::vector<bool>> closedList(gridDepth, std::vector<bool>(gridWidth, false));

    for (int z = 0; z < gridDepth; ++z)
    {
        for (int x = 0; x < gridWidth; ++x)
        {
            records[z][x].x = x;
            records[z][x].z = z;
            records[z][x].gCost = 1e9f;
        }
    }

    std::priority_queue<OpenNode, std::vector<OpenNode>, std::greater<OpenNode>> openList;

    records[startZ][startX].gCost = 0.0f;
    records[startZ][startX].hCost = CalcHeuristic(startX, startZ, goalX, goalZ);
    openList.push({ startX, startZ, records[startZ][startX].fCost() });

    // 8方向の移動オフセット
    const int dirX[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    const int dirZ[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
    const float moveCost[8] = { 1.0f, 1.41421356f, 1.0f, 1.41421356f, 1.0f, 1.41421356f, 1.0f, 1.41421356f };

    bool pathFound = false;

    while (!openList.empty())
    {
        OpenNode current = openList.top();
        openList.pop();

        int cx = current.x;
        int cz = current.z;

        if (closedList[cz][cx]) continue;
        closedList[cz][cx] = true;

        if (cx == goalX && cz == goalZ)
        {
            pathFound = true;
            break;
        }

        for (int i = 0; i < 8; ++i)
        {
            int nx = cx + dirX[i];
            int nz = cz + dirZ[i];

            if (nx < 0 || nx >= gridWidth || nz < 0 || nz >= gridDepth) continue;
            if (closedList[nz][nx] || !grid[nz][nx].walkable) continue;

            // 斜め移動時、隣接する縦横のマスが壁なら角の引っかかり防止のためスキップ
            if (dirX[i] != 0 && dirZ[i] != 0)
            {
                if (!grid[cz][nx].walkable || !grid[nz][cx].walkable)
                {
                    continue;
                }
            }

            float newGCost = records[cz][cx].gCost + moveCost[i];
            if (newGCost < records[nz][nx].gCost)
            {
                records[nz][nx].gCost = newGCost;
                records[nz][nx].hCost = CalcHeuristic(nx, nz, goalX, goalZ);
                records[nz][nx].parentX = cx;
                records[nz][nx].parentZ = cz;
                openList.push({ nx, nz, records[nz][nx].fCost() });
            }
        }
    }

    if (!pathFound)
    {
        resultPath.push_back(goalPos);
        return resultPath;
    }

    // ゴールから親を辿って経路を復元
    std::vector<VECTOR> rawPath;
    int currX = goalX;
    int currZ = goalZ;
    while (!(currX == startX && currZ == startZ))
    {
        rawPath.push_back(grid[currZ][currX].worldPos);
        int px = records[currZ][currX].parentX;
        int pz = records[currZ][currX].parentZ;
        currX = px;
        currZ = pz;
    }
    std::reverse(rawPath.begin(), rawPath.end());
    rawPath.push_back(goalPos);

    // グリッドのギザギザを直線ショートカットで滑らかにする
    return SmoothPath(field, startPos, rawPath, agentRadius);
}

std::vector<VECTOR> Pathfinder::SmoothPath(const Field& field, const VECTOR& startPos, const std::vector<VECTOR>& rawPath, float agentRadius) const
{
    if (rawPath.size() <= 1) return rawPath;

    std::vector<VECTOR> smoothed;
    VECTOR currentAnchor = startPos;
    size_t index = 0;

    while (index < rawPath.size())
    {
        // 現在のアンカー地点から「直接ぶつからずに進める最も遠いウェイポイント」を探す
        size_t furthestVisible = index;
        for (size_t testIdx = rawPath.size() - 1; testIdx > index; --testIdx)
        {
            if (field.CanMoveDirect(currentAnchor, rawPath[testIdx], agentRadius))
            {
                furthestVisible = testIdx;
                break;
            }
        }

        smoothed.push_back(rawPath[furthestVisible]);
        currentAnchor = rawPath[furthestVisible];
        index = furthestVisible + 1;
    }

    return smoothed;
}