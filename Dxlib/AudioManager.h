// AudioManager.h
#pragma once
#include "DxLib.h"
#include <unordered_map>
#include <string>
#include <algorithm>

class AudioManager
{
public:
    static AudioManager& Instance()
    {
        static AudioManager instance;
        return instance;
    }

    // 音声のロード（起動時に呼ぶ）
    void Load(const std::string& key, const char* filePath)
    {
        if (sounds.find(key) == sounds.end())
        {
            sounds[key] = LoadSoundMem(filePath);
        }
    }

    // 音声の再生（playType: DX_PLAYTYPE_BACK / DX_PLAYTYPE_LOOP, volume: 0.0f〜1.0f）
    void Play(const std::string& key, int playType = DX_PLAYTYPE_BACK, float volume = 1.0f)
    {
        auto it = sounds.find(key);
        if (it != sounds.end() && it->second != -1)
        {
            int clampedVol = static_cast<int>((std::clamp)(volume, 0.0f, 1.0f) * 255.0f);
            ChangeVolumeSoundMem(clampedVol, it->second);

            // ループ再生の場合は、既に再生中かチェックして多重再生を防ぐ
            if (playType == DX_PLAYTYPE_LOOP && CheckSoundMem(it->second) == 1) return;

            PlaySoundMem(it->second, playType);
        }
    }

    // 音声の停止（ループ再生を止める時に呼ぶ）
    void Stop(const std::string& key)
    {
        auto it = sounds.find(key);
        if (it != sounds.end() && it->second != -1)
        {
            StopSoundMem(it->second);
        }
    }

    // 登録済みの全音声を停止
    void StopAll()
    {
        for (const auto& pair : sounds)
        {
            if (pair.second != -1)
            {
                StopSoundMem(pair.second);
            }
        }
    }

private:
    std::unordered_map<std::string, int> sounds;
};