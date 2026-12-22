#pragma once
#include "IController.h"

class Character;

class PlayerController : public IController
{
public:
    CommandState GetCommand(const Character& owner, const GameContext& context) const override;
};