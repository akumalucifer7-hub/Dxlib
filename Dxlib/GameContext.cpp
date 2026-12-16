#include "GameContext.h"
#include "Character.h"

Character* GameContext::GetNearestEnemy(const VECTOR& fromPos) const
{
    if (!enemies) return nullptr;

    Character* nearest = nullptr;
    float minDistSq = 1e12f;

    for (const auto& enemy : *enemies)
    {
        if (!enemy || enemy->GetIsDead()) continue;

        VECTOR diff = VSub(enemy->GetPos(), fromPos);
        diff.y = 0.0f;
        float distSq = VSquareSize(diff);
        if (distSq < minDistSq)
        {
            minDistSq = distSq;
            nearest = enemy.get();
        }
    }
    return nearest;
}

Character* GameContext::GetBossEnemy() const
{
    if (!enemies) return nullptr;

    for (const auto& enemy : *enemies)
    {
        if (enemy && enemy->GetIsBoss())
        {
            return enemy.get();
        }
    }
    return nullptr;
}

std::vector<const Character*> GameContext::GetNonBossEnemies() const
{
    std::vector<const Character*> result;
    if (!enemies) return result;

    for (const auto& enemy : *enemies)
    {
        if (enemy && !enemy->GetIsBoss() && !enemy->GetIsDead())
        {
            result.push_back(enemy.get());
        }
    }
    return result;
}