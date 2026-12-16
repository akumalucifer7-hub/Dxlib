#include "Villain.h"
#include "StateIdle.h"
#include "AIController.h"
#include "Player.h"
#include"StageConfig.h"
Villain::~Villain()
{
    if (modelHandle != -1)
    {
        MV1DeleteModel(modelHandle);
        modelHandle = -1;
    }
}
void Villain::LoadModelAndWeapons(const StageConfig& config)
{
	SetModelPaths(config.enemies[0].modelPath, config.enemies[0].weaponPath);
}
void Villain::Init(const GameContext& context)
{
	LoadModelAndWeapons(GetStageConfig(StageID::NormalStage)); // デフォルトステージのモデルと武器をロード
    if (modelHandle != -1)
    {
        MV1DeleteModel(modelHandle);
        modelHandle = -1;
    }

    animstate = Animstate();
    ResetLifeState();
    
    MV1SetLoadModelUsePhysicsMode(DX_LOADMODEL_PHYSICS_DISABLE);
    modelHandle = MV1LoadModel(modelPath.c_str());
    centerFrameIndex = MV1SearchFrame(modelHandle, "センター");

    // ※ pos は外部（GameScene::CreateEnemy）で設定されたスポーン座標をそのまま使用する
    weapon1.InitWeapon(weaponPath.c_str(), "センター");
    weapon2.InitWeapon(weaponPath.c_str(), "センター");

    // 1. 被弾用 AABB (Hurtbox) 設定
    collision.SetLocalHurtbox({
        VGet(-3.5f, 0.0f, -3.0f),
        VGet(3.5f, 18.0f, 3.0f)
        });

    // 2. 攻撃 AABB (Hitbox) 登録
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack1),
        {
            0.3f, 0.7f,
            { VGet(-5.0f, 0.0f, 0.0f), VGet(5.0f, 17.0f, -15.0f) }
        }
    );
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack2),
        {
            0.3f, 0.7f,
            { VGet(-5.0f, 0.0f, 0.0f), VGet(5.0f, 17.0f, -15.0f) }
        }
    );
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack3),
        {
            0.3f, 0.7f,
            { VGet(-5.0f, 0.0f, 0.0f), VGet(5.0f, 17.0f, -15.0f) }
        }
    );
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack4),
        {
            0.3f, 0.7f,
            { VGet(-5.0f, 0.0f, 0.0f), VGet(5.0f, 17.0f, -15.0f) }
        }
    );

    // AIコントローラー・ステート初期化
    controller = std::make_unique<AIController>();
    ChangeState(std::make_unique<StateIdle>(), context);

    if (context.animator)
    {
        context.animator->initAnimator(modelHandle, animstate, static_cast<int>(CharacterStateID::Idle));
    }
    
}

void Villain::Update(const GameContext& context)
{
    MV1SetPosition(modelHandle, pos);

    Character::Update(context);
    weapon1.AttachWeapon(modelHandle, "右中指１", 0.0f, -0.3f, 0.0f, 0.0f, 90.0f, 0.0f);
    weapon2.AttachWeapon(modelHandle, "左中指１", 0.0f, -0.3f, 0.0f, 0.0f, 90.0f, 0.0f);

    Character::FrameRotate();
}

void Villain::OnTakeDamage(const GameContext& context)
{
    Character::OnTakeDamage(context);
    if (context.player)
    {
        HP = HP - context.player->GetAttackPower();
    }
}

void Villain::Draw()
{
    if (modelHandle != -1)
    {
        MV1DrawModel(modelHandle);
    }
    
    weapon1.DrawWeapon();
    weapon2.DrawWeapon();
}

void Villain::DrawDebug()
{
    collision.DrawDebug(*this);
}