#pragma once
#include "DxLib.h"
#include <string>
#include <vector>

enum class StageID
{
    NormalStage, // 通常ステージ
    ExtraStage   // エクストラステージ
};

// 敵のバリエーション（派生クラスが増えたらここに追加）
enum class EnemyType
{
    DualBladeBoss, // 既存の双剣タイプ (Villain)
    LightSoldier,  // 軽量近接タイプ
    HeavyKnight    // 重装タイプ
};

// 敵1体ごとの配置・ステータス・モデル定義
struct EnemySpawnInfo
{
    EnemyType type;
    VECTOR spawnPos;
    float maxHP;
    int maxComboSteps;
    bool isBoss = false;
    std::string modelPath = "Assets/3Dmodel/koharu_rikka_natsufuku_mmd_vrm/KoharuRikka_Natsufuku.pmx";
    std::string weaponPath = "Assets/3Dmodel/weapons/マチェット/マチェット.pmx";
};

struct StageConfig
{
    StageID id;
    std::string stageName;
    std::string fieldModelPath;
    std::string skyModelPath;
    std::vector<EnemySpawnInfo> enemies;
};

inline StageConfig GetStageConfig(StageID id)
{
    const std::string defaultModel = "Assets/3Dmodel/koharu_rikka_natsufuku_mmd_vrm/KoharuRikka_Natsufuku.pmx";
    const std::string defaultWeapon = "Assets/3Dmodel/weapons/マチェット/マチェット.pmx";

    if (id == StageID::ExtraStage)
    {
        return {
            StageID::ExtraStage,
            "EXTRA STAGE",
            "Assets/3Dmodel/Field/美術館中庭/コンクリステージ.pmx",
            "Assets/3Dmodel/Field/Ruin/01_Ruin_Sky.pmx",
            {
                // ボス1体 ＋ 護衛2体の計3体を同時配置（敵ごとに modelPath / weaponPath を変更可能）
                { EnemyType::DualBladeBoss, VGet(0.0f, 0.0f,  50.0f), 150.0f, 4, true,  defaultModel, defaultWeapon },
                { EnemyType::LightSoldier,  VGet(-25.0f, 0.0f, 35.0f),  60.0f, 2, false, defaultModel, defaultWeapon },
                { EnemyType::LightSoldier,  VGet(25.0f, 0.0f,  35.0f),  60.0f, 2, false, defaultModel, defaultWeapon }
            }
        };
    }

    // 通常ステージ
    return {
        StageID::NormalStage,
        "STAGE 1",
        "Assets/3Dmodel/Field/鼬処コンクリステージ_MMD/コンクリステージ.pmx",
        "Assets/3Dmodel/Field/Ruin/01_Ruin_Sky.pmx",
        {
            { EnemyType::DualBladeBoss, VGet(0.0f, 0.0f, 30.0f), 100.0f, 2, true, defaultModel, defaultWeapon }
        }
    };
}