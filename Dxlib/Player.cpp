#include "Player.h"
#include"Villain.h"
#include "StateIdle.h"
#include "PlayerController.h"
#include"InputValidation.h"
Player::~Player() = default;
void Player::Init(const GameContext& context)
{

    // 旧モデルの削除
    if (modelHandle != -1)
    {
        MV1DeleteModel(modelHandle);
        modelHandle = -1;
    }

    //アニメーション状態のリセット
    animstate = Animstate();

    modelHandle = MV1LoadModel("Assets/3Dmodel/natsuki_karin_mmd_vrm/夏色花梨.pmx");
    centerFrameIndex = MV1SearchFrame(modelHandle, "センター");
    SwordItems.InitWeapon("Assets/3Dmodel/weapons/匙式大直剣/匙式大直剣.pmx", "グリップ1");
    SwordItems.SetTrailConfig(Weapon::BladeAxis::PlusY, 1.5f, 12.0f, 0.18f);
    GunItemsRight.InitWeapon("Assets/3Dmodel/weapons/DesertEagle_MMD/DesertEagle.pmx", "全ての親");
    GunItemsLeft.InitWeapon("Assets/3Dmodel/weapons/DesertEagle_MMD/DesertEagle.pmx", "全ての親");

    MV1SetLoadModelUsePhysicsMode(DX_LOADMODEL_PHYSICS_REALTIME);
    GunItemsLeft.SetShapes("ステンレス", 1.0f);
	Character::SetHP(maxHP); // 初期HPを設定

    // 当たり判定 (Collision) の初期化
    // 1. 被弾用 AABB (Hurtbox) のローカルサイズ設定
    collision.SetLocalHurtbox({
        VGet(-3.0f, 0.0f, -2.5f), // 最小座標 (Min)
        VGet(3.0f, 20.0f, 2.5f)   // 最大座標 (Max)
        });

    // 2. 攻撃用 AABB (Hitbox) テーブルの登録
    // Attack1 (アニメーションID = static_cast<int>(CharacterStateID::Attack1))
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack1),
        {
            0.2f, 0.5f, // 発生時間 (開始 20% ? 終了 50%)
            { VGet(-15.0f, 0.0f, 0.0f), VGet(20.0f, 16.0f, -15.0f) } // ローカル AABB 範囲
        }
    );

    // Attack2 (コンボ2段目)
    collision.RegisterAttackHitbox(
        static_cast<int>(CharacterStateID::Attack2),
        {
            0.2f, 0.6f,
            { VGet(-15.0f, 0.0f, 0.0f), VGet(15.0f, 16.0f, -15.0f) }
        }
    );
	// Attack3 (コンボ3段目)
	collision.RegisterAttackHitbox(
		static_cast<int>(CharacterStateID::Attack3),
		{
			0.2f, 0.7f,
			{ VGet(-15.0f, 0.0f, 0.0f), VGet(15.0f, 16.0f, -15.0f) }
		}
	);
	// Attack4 (コンボ4段目)
	collision.RegisterAttackHitbox(
		static_cast<int>(CharacterStateID::Attack4),
		{
			0.2f, 0.8f,
			{ VGet(-10.0f, 0.0f, 0.0f), VGet(10.0f, 16.0f, -15.0f) }
		}
	);

    // コントローラー・ステート初期化
    controller = std::make_unique<PlayerController>();
    ChangeState(std::make_unique<StateIdle>(), context);

    if (context.animator)
    {
        context.animator->initAnimator(modelHandle, animstate, static_cast<int>(CharacterStateID::Idle));
    }
    pos = VGet(0.0f, 0.0f, -60.0f);

}

void Player::Update(const GameContext& context)
{
    // 基底クラスの物理計算・ステート更新・アニメーション処理
    Character::Update(context);

    // フレーム位置の補正と武器のアタッチ
    Character::FrameRotate();
    AttatchItems();

    // ★ アタッチ完了後の最新ボーン位置で軌跡を更新
    SwordItems.UpdateTrail(context.deltaTime);
}

void Player::OnTakeDamage(const GameContext& context)
{
	Character::OnTakeDamage(context);
	HP = HP - context.villain->GetAttackPower();
}

void Player::AttatchItems()
{
    if (isMeleeAttacking)
    {
        SwordItems.AttachWeapon(modelHandle, "右中指１", 0.2f, -0.4f, 0.0f, 0.0f, 0.0f, -90.0f);
    }
    else
    {
        SwordItems.AttachWeapon(modelHandle, "上半身", -4.0f, 6.5f, 1.5f, -135.0f, 90.0f, 0.0f);
        GunItemsRight.AttachWeapon(modelHandle, "右中指１", 0.3f, -0.3f, -0.15f, 0.0f, 90.0f, -90.0f);
        GunItemsLeft.AttachWeapon(modelHandle, "左中指１", -0.3f, -0.3f, -0.15f, 0.0f, -90.0f, 90.0f);
    }
}



void Player::Draw()
{
    // 基底クラスのモデル描画
    Character::Draw();

    // 武器と斬撃軌跡の描画
    SwordItems.DrawWeapon();
    SwordItems.DrawTrail();

    if (!isMeleeAttacking)
    {
        GunItemsRight.DrawWeapon();
        GunItemsLeft.DrawWeapon();
    }
}

void Player::DrawDebug()
{
    // 当たり判定のデバッグ枠と、軌跡の開始点(緑)・先端点(赤)を描画
    collision.DrawDebug(*this);
    SwordItems.DrawTrailDebugPoints();
    DrawFormatString(10, 500, GetColor(255, 255, 255), "AnimID: %d, AttachIndex: %d", currentAnimID, animstate.AttachIndex);
}