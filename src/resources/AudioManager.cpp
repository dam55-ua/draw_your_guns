#include "AudioManager.hpp"
#include "ResourceManager.hpp"

namespace
{
    const char* SOUNDS_DIR = "assets/sounds/";
}

AudioManager& AudioManager::Get()
{
    static AudioManager instance;
    return instance;
}

Sound& AudioManager::GetSound(const std::string& path)
{
    auto it = sounds.find(path);
    if (it != sounds.end())
    {
        return it->second;
    }

    Sound sound = {};
    const std::string file = ResourceManager::Get().GetBasePath() + SOUNDS_DIR + path;

    if (FileExists(file.c_str()))
    {
        sound = LoadSound(file.c_str());
    }

    if (sound.frameCount == 0)
    {
        TraceLog(LOG_WARNING, "AudioManager: no se pudo cargar el sonido %s",
                 path.c_str());
    }

    return sounds[path] = sound;
}

void AudioManager::PlaySfx(const char* path, float volume, float pitch)
{
    if (!IsAudioDeviceReady()) return;

    Sound& sound = GetSound(path);
    if (sound.frameCount == 0) return;

    SetSoundVolume(sound, volume);
    SetSoundPitch(sound, pitch);
    PlaySound(sound);
}

void AudioManager::PlaySfxVariant(const char* basePath, int variants)
{
    if (variants < 1) return;

    const std::string path = std::string(basePath) + "_" +
                             std::to_string(GetRandomValue(1, variants)) + ".wav";
    PlaySfx(path.c_str());
}

void AudioManager::UnloadAll()
{
    for (auto& entry : sounds)
    {
        if (entry.second.frameCount > 0)
        {
            UnloadSound(entry.second);
        }
    }
    sounds.clear();
}
