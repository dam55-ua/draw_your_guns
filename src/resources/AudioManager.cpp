#include "AudioManager.hpp"
#include "ResourceManager.hpp"
#include <algorithm>

namespace
{
    const char* SOUNDS_DIR = "assets/sounds/";
    const float MUSIC_FADE_SECONDS = 0.4f;   // lo que tarda en bajar o en subir

    std::string FullPath(const std::string& path)
    {
        return ResourceManager::Get().GetBasePath() + SOUNDS_DIR + path;
    }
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
    const std::string file = FullPath(path);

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

Music& AudioManager::GetMusic(const std::string& path)
{
    auto it = tracks.find(path);
    if (it != tracks.end())
    {
        return it->second;
    }

    Music music = {};
    const std::string file = FullPath(path);

    if (FileExists(file.c_str()))
    {
        music = LoadMusicStream(file.c_str());
    }

    if (music.frameCount == 0)
    {
        TraceLog(LOG_WARNING, "AudioManager: no se pudo cargar la música %s",
                 path.c_str());
    }

    return tracks[path] = music;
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

void AudioManager::PlayMusic(const char* path, bool loop)
{
    requestedMusic = path;
    requestedLoop = loop;
}

void AudioManager::Update(float deltaTime)
{
    if (!IsAudioDeviceReady()) return;

    const float step = deltaTime / MUSIC_FADE_SECONDS;

    if (currentMusic != requestedMusic)
    {
        musicFade = std::max(0.0f, musicFade - step);

        // Si no suena nada (no había pista, faltaba el archivo o ya terminó)
        // no hay nada que bajar y la nueva entra directamente.
        const bool playing = !currentMusic.empty() &&
                             IsMusicStreamPlaying(GetMusic(currentMusic));

        if (musicFade <= 0.0f || !playing)
        {
            if (playing) StopMusicStream(GetMusic(currentMusic));

            currentMusic = requestedMusic;
            musicFade = 0.0f;

            if (!currentMusic.empty())
            {
                Music& next = GetMusic(currentMusic);
                if (next.frameCount > 0)
                {
                    next.looping = requestedLoop;
                    SetMusicVolume(next, 0.0f);
                    PlayMusicStream(next);
                }
            }
        }
    }
    else
    {
        musicFade = std::min(1.0f, musicFade + step);
    }

    if (currentMusic.empty()) return;

    Music& music = GetMusic(currentMusic);
    if (!IsMusicStreamPlaying(music)) return;   // no se cargó o ya terminó

    SetMusicVolume(music, musicFade);
    UpdateMusicStream(music);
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

    for (auto& entry : tracks)
    {
        if (entry.second.frameCount > 0)
        {
            UnloadMusicStream(entry.second);
        }
    }
    tracks.clear();
    currentMusic.clear();
    requestedMusic.clear();
    musicFade = 0.0f;
}
