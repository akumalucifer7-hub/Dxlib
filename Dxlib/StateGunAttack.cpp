#include "StateGunAttack.h"
#include "StateIdle.h"
#include "Player.h"
#include "AudioManager.h"
#include "Bullet.h"
#include "EffectManager.h"

void GunAttackState::OnEnter(Character& owner, const GameContext& context)
{
    owner.SetAnimation(static_cast<int>(Character::CharacterStateID::GunAttack), false,true);
    hasFired = false;
    isNextAttackRequested = false; // 念のため初期化

		if (context.enemies)
		{
			VECTOR myPos = owner.GetPos();
			bool hasTarget = false;
			VECTOR targetPos = VGet(0.0f, 0.0f, 0.0f);
			// 生存している中で最も近い敵を向く
			float minDistSq = 0.0f;
			for (const auto& enemy : *context.enemies)
			{
				if (!enemy || enemy->GetIsDead()) continue;
				VECTOR diff = VSub(enemy->GetPos(), myPos);
				diff.y = 0.0f;
				float distSq = VSquareSize(diff);
				if (!hasTarget || distSq < minDistSq)
				{
					minDistSq = distSq;
					targetPos = enemy->GetPos();
					hasTarget = true;
				}
			}
			if (hasTarget)
			{
				VECTOR dirToTarget = VSub(targetPos, myPos);
				dirToTarget.y = 0.0f; // 水平方向のみ
				dirToTarget = VNorm(dirToTarget);
				float angleToTarget = atan2f(-dirToTarget.x, -dirToTarget.z);
				owner.SetAngle(angleToTarget);
			}
		}
    
}

void GunAttackState::Update(Character& owner, const GameContext& context)
{
    // 入力の受け付け
    if (owner.GetController())
    {
        CommandState cmd = owner.GetController()->GetCommand(owner, context);
        if (cmd.isGunAttack) // 銃攻撃の入力フラグ
        {
            isNextAttackRequested = true;
        }
    }

    Player* pPlayer = dynamic_cast<Player*>(&owner);
    float normTime = owner.GetAnimNormalizedTime();

    // --- 弾の発射処理 ---
    // (normTime が 0.35f 以上のタイミングで発射)
    if (!hasFired && normTime >= 0.35f)
    {
        if (pPlayer)
        {
            Weapon& rightGun = pPlayer->GetRightGun();
            Weapon& leftGun = pPlayer->GetLeftGun();
            VECTOR muzzlePos1 = rightGun.GetMuzzlePosition();
            VECTOR muzzzlePos2 = leftGun.GetMuzzlePosition();

            float angle = pPlayer->GetAngle();
            VECTOR forwardDir = VGet(-sinf(angle), 0.0f, -cosf(angle));
            forwardDir = VNorm(forwardDir);

            BulletManager::Instance().SpawnBullet(muzzlePos1, forwardDir, 180.0f);
            BulletManager::Instance().SpawnBullet(muzzzlePos2, forwardDir, 180.0f);

            float effectRotY = angle + DX_PI_F;
            EffectManager::Instance().Play("MuzzleFlash", muzzlePos1, effectRotY, 1.0f);
            EffectManager::Instance().Play("MuzzleFlash", muzzzlePos2, effectRotY, 1.0f);

            AudioManager::Instance().Play("GunShot", DX_PLAYTYPE_BACK);
            hasFired = true;
        }
    }

    // 連射（キャンセル）の処理
    //発射後（例えばアニメーション進行度が55%以降）に入力があれば次弾へ即遷移
    //キャンセル可能になるタイミング (0.55f) は、アニメーションの速度に合わせて調整してください。
    const float cancelTiming = 0.55f;
    if (hasFired && isNextAttackRequested && normTime >= cancelTiming)
    {
        owner.ChangeState(std::make_unique<GunAttackState>(), context);
        return; // ChangeState後は以降の処理を行わずに抜ける
    }

    // --- アニメーションが最後まで再生された場合 ---
    // キャンセル入力がなく、アニメーションが終了したらIdleへ戻る
    if (owner.GetIsAnimationEnd())
    {
        owner.ChangeState(std::make_unique<StateIdle>(), context);
    }
}

void GunAttackState::OnExit(Character& owner, const GameContext& context)
{
}