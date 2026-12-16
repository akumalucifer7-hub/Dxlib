#include "StateDead.h"
#include "Character.h"

void StateDead::OnEnter(Character& character, const GameContext& context)
{
    character.SetCurrentStateID(Character::CharacterStateID::Death);
    character.SetAnimation(static_cast<int>(Character::CharacterStateID::Death), false);
    character.SetIsInvincible(true);
    character.SetIsMeleeAttacking(false);
}

void StateDead::Update(Character& character, const GameContext& context)
{
    if (character.GetIsAnimationEnd())
    {
        character.SetIsDeadMotionFinished(true);
    }
}

void StateDead::OnExit(Character& character, const GameContext& context)
{
}