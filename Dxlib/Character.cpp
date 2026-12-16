#include "Character.h"
#include "ICharacterState.h"
#include "StateDamage.h"
#include "StateDead.h"
#include "GameContext.h"
#include "Field.h"

Character::Character() = default;
Character::~Character() = default;

AABB Character::GetHurtboxAABB() const
{
    return collision.GetHurtboxAABB(*this);
}

bool Character::GetCurrentAttackAABB(AABB& outAABB) const
{
    return collision.GetCurrentAttackAABB(*this, outAABB);
}

void Character::DrawDebug()
{
    collision.DrawDebug(*this);
}

void Character::OnTakeDamage(const GameContext& context)
{
    if (!isInvincible && !isDead)
    {
        ChangeState(std::make_unique<StateDamage>(), context);
    }
}

Character::CharacterStateID Character::GetAttackAnimID(int comboStep) const
{
    switch (comboStep)
    {
    case 1: return CharacterStateID::Attack1;
    case 2: return CharacterStateID::Attack2;
    case 3: return CharacterStateID::Attack3;
    case 4: return CharacterStateID::Attack4;
    default: return CharacterStateID::Attack1;
    }
}

void Character::Init(const GameContext& context)
{
    ResetLifeState();
}

void Character::Update(const GameContext& context)
{
    // 体力が0以下になったら、いかなるステートからでも強制的に死亡ステートへ移行
    if (HP <= 0.0f && !isDead)
    {
        HP = 0.0f;
        isDead = true;
        ChangeState(std::make_unique<StateDead>(), context);
    }

    if (currentState)
    {
        currentState->Update(*this, context);
    }

    UpdateTransform();

    if (modelHandle != -1 && context.animator)
    {
        context.animator->updateAnimator(
            modelHandle,
            animstate,
            currentAnimID,
            isAnimLoop,
            context.deltaTime
        );
    }

    UpdatePhysics(context);
}

void Character::ChangeState(std::unique_ptr<ICharacterState> newState, const GameContext& context)
{
    // すでに死亡ステートに入っている場合は他のステートへ上書きさせない
    if (isDead && currentStateID == CharacterStateID::Death)
    {
        return;
    }

    if (currentState)
    {
        currentState->OnExit(*this, context);
    }

    currentState = std::move(newState);

    if (currentState)
    {
        currentState->OnEnter(*this, context);
    }
}

void Character::UpdatePhysics(const GameContext& context)
{
    float groundY = -9999.0f;
    if (context.field && context.field->CheckGround(pos, groundY))
    {
        isGround = true;
    }
    else
    {
        velocityY += gravity;
        isGround = false;
    }

    pos.y += velocityY;

    if (pos.y <= groundY || (isGround && pos.y <= groundY + 3.0f))
    {
        pos.y = groundY;
        velocityY = 0.0f;
        isGround = true;
    }
}

void Character::UpdateTransform()
{
    MATRIX rotMat = MGetRotY(angle);
    MATRIX transMat = MGetTranslate(pos);
    MV1SetMatrix(modelHandle, MMult(rotMat, transMat));
}

void Character::FrameRotate()
{
    MV1ResetFrameUserLocalMatrix(modelHandle, centerFrameIndex);
    MATRIX rootMatrix = MV1GetFrameLocalMatrix(modelHandle, centerFrameIndex);
    rootMatrix.m[3][0] = 0.0f;
    rootMatrix.m[3][2] = 0.0f;
    MV1SetFrameUserLocalMatrix(modelHandle, centerFrameIndex, rootMatrix);
}

void Character::AttatchItems()
{
}

void Character::Draw()
{
    if (modelHandle != -1)
    {
        MV1DrawModel(modelHandle);
    }
}