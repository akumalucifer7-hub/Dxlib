#pragma once
#include "ICharacterState.h"

class StateDamage : public ICharacterState
{
public:
    StateDamage(float knockbackSpeed = 100.0f, float stunDuration = 0.45f)
        : knockbackSpeed(knockbackSpeed)
        , stunTimer(stunDuration)
    {
    }

    void OnEnter(Character& owner, const GameContext& context) override;
    void Update(Character& owner, const GameContext& context) override;
    void OnExit(Character& owner, const GameContext& context) override;

private:
    float knockbackSpeed = 50.0f; // ノックバック速度
    float stunTimer = 0.45f;      // 最低硬直時間（秒）
};