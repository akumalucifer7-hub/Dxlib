#include "StateDead.h"
#include "Character.h"

void StateDead::OnEnter(Character& character, const GameContext& context)
{
    // 死亡アニメーションをループなし（false）で再生
    character.SetAnimation(static_cast<int>(Character::CharacterStateID::Death), false);

    // 死亡中に追加ダメージやノックバックを受けないよう無敵状態にする
    character.SetIsInvincible(true);
    character.SetIsMeleeAttacking(false);
}

void StateDead::Update(Character& character, const GameContext& context)
{
    // 死亡モーションが最後まで再生されたら完了フラグを立てる
    if (character.GetIsAnimationEnd())
    {
        character.SetIsDeadMotionFinished(true);
    }
}

void StateDead::OnExit(Character& character, const GameContext& context)
{
}