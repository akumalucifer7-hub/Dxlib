#pragma once
#include <vector>
#include <memory>
#include "DxLib.h"

class Field;
class InputValidation;
class Animator;
class Camera;
class Player;
class Villain;
class Character;
class StageConfig;
struct GameContext
{
    Field* field = nullptr;
    InputValidation* input = nullptr;
    Animator* animator = nullptr;
    Camera* camera = nullptr;
    Player* player = nullptr;
    Villain* villain = nullptr; // 既存UI・弾丸処理との互換用（先頭のボスを指す）
    float deltaTime = 0.016f;

    // 複数敵管理用リスト
    const std::vector<std::unique_ptr<Character>>* enemies = nullptr;

    // 指定座標から最も近い生存中の敵を取得
    Character* GetNearestEnemy(const VECTOR& fromPos) const;

    // ボス属性を持つ敵を取得
    Character* GetBossEnemy() const;
	// ボス属性を持たない敵のリストを取得
    std::vector<const Character*> GetNonBossEnemies() const;
};