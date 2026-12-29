#include "AudioManager.hpp"
#include "ResourceManager.hpp"
#include <algorithm>

namespace
{
    const char* SOUNDS_DIR = "assets/sounds/";
    const float MUSIC_FADE_SECONDS = 0.4f;   // lo que tarda en bajar o en subir

    // Audio preparado por adelantado: dos mitades de 1/4 de segundo a 44,1 kHz,
    // para que la música no se corte si un frame se alarga. El valor por
    // defecto depende de la versión de raylib (la 5.5 solo guarda unos 66 ms).
    const int STREAM_BUFFER_FRAMES = 11025;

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

// Abre un archivo en streaming desde memoria. Si no se puede, avisa y lo
// devuelve vacío.
Music AudioManager::LoadStream(const std::string& path)
{
    Music music = {};
    std::vector<unsigned char>& bytes = streamFiles[path];

    if (bytes.empty())
    {
        const std::string file = FullPath(path);
        int size = 0;
        unsigned char* data = FileExists(file.c_str()) ? LoadFileData(file.c_str(), &size) : nullptr;
        if (data != nullptr)
        {
            bytes.assign(data, data + size);
            UnloadFileData(data);
        }
    }

    if (!bytes.empty())
    {
        SetAudioStreamBufferSizeDefault(STREAM_BUFFER_FRAMES);
        music = LoadMusicStreamFromMemory(GetFileExtension(path.c_str()), bytes.data(),
                                          static_cast<int>(bytes.size()));
    }

    if (music.frameCount == 0)
    {
        TraceLog(LOG_WARNING, "AudioManager: no se pudo cargar %s", path.c_str());
    }

    return music;
}

void AudioManager::Preload()
{
    if (!IsAudioDeviceReady()) return;

    const std::string dir = FullPath("");
    if (!DirectoryExists(dir.c_str())) return;

    const FilePathList files = LoadDirectoryFilesEx(dir.c_str(), ".wav;.ogg", true);
    for (unsigned int i = 0; i < files.count; ++i)
    {
        // La clave es la misma que usa PlaySfx: relativa y con '/' (en Windows
        // raylib devuelve '\\').
        std::string path = files.paths[i];
        std::replace(path.begin(), path.end(), '\\', '/');
        const std::size_t start = path.find(SOUNDS_DIR);
        if (start == std::string::npos) continue;
        path = path.substr(start + std::string(SOUNDS_DIR).size());
        path.erase(0, path.find_first_not_of('/'));

        if (IsFileExtension(path.c_str(), ".ogg")) GetMusic(path);
        else                                       GetSound(path);
    }
    UnloadDirectoryFiles(files);
}

Music& AudioManager::GetMusic(const std::string& path)
{
    auto it = tracks.find(path);
    if (it != tracks.end())
    {
        return it->second;
    }

    return tracks[path] = LoadStream(path);
}

void AudioManager::PlaySfx(const char* path, float volume, float pitch)
{
    if (!IsAudioDeviceReady()) return;

    Sound& sound = GetSound(path);
    if (sound.frameCount == 0) return;

    SetSoundVolume(sound, volume * sfxVolume);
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

void AudioManager::PlayLoop(const char* id, const char* path, float pitch)
{
    if (!IsAudioDeviceReady()) return;

    auto it = loops.find(id);

    // Mismo id con otro archivo: se cambia el sonido de ese bucle.
    if (it != loops.end() && it->second.path != path)
    {
        if (it->second.stream.frameCount > 0) UnloadMusicStream(it->second.stream);
        loops.erase(it);
        it = loops.end();
    }

    if (it == loops.end())
    {
        it = loops.emplace(id, Loop{ path, LoadStream(path), pitch }).first;
        it->second.stream.looping = true;

        if (it->second.stream.frameCount > 0)
            ::SetMusicPitch(it->second.stream, pitch);
    }
    else if (it->second.pitch != pitch)
    {
        // El bucle ya existe: solo cambiamos el pitch, sin reiniciarlo.
        it->second.pitch = pitch;
        ::SetMusicPitch(it->second.stream, pitch);
    }

    const Music& stream = it->second.stream;
    if (stream.frameCount > 0 && !IsMusicStreamPlaying(stream))
    {
        ::SetMusicVolume(stream, sfxVolume);
        PlayMusicStream(stream);
    }
}

void AudioManager::StopLoop(const char* id)
{
    auto it = loops.find(id);
    if (it != loops.end() && IsMusicStreamPlaying(it->second.stream))
    {
        StopMusicStream(it->second.stream);
    }
}

void AudioManager::StopAllLoops()
{
    for (auto& entry : loops)
    {
        StopLoop(entry.first.c_str());
    }
}

void AudioManager::PlayMusic(const char* path, bool loop)
{
    requestedMusic = path;
    requestedLoop = loop;
}

// Las funciones con :: son las de raylib, que se llaman igual que las nuestras.
void AudioManager::ApplyMasterVolume() const
{
    if (IsAudioDeviceReady())
    {
        ::SetMasterVolume(muted ? 0.0f : masterVolume);
    }
}

void AudioManager::SetMasterVolume(float v)
{
    masterVolume = std::clamp(v, 0.0f, 1.0f);
    ApplyMasterVolume();
}

void AudioManager::SetMuted(bool value)
{
    muted = value;
    ApplyMasterVolume();
}

// Update aplica el volumen nuevo a la música y a los bucles que ya suenan.
void AudioManager::SetMusicVolume(float v)
{
    musicVolume = std::clamp(v, 0.0f, 1.0f);
}

void AudioManager::SetSfxVolume(float v)
{
    sfxVolume = std::clamp(v, 0.0f, 1.0f);
}

void AudioManager::Update(float deltaTime)
{
    if (!IsAudioDeviceReady()) return;

    for (auto& entry : loops)
    {
        if (IsMusicStreamPlaying(entry.second.stream))
        {
            ::SetMusicVolume(entry.second.stream, sfxVolume);
            UpdateMusicStream(entry.second.stream);
        }
    }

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
                    ::SetMusicVolume(next, 0.0f);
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

    ::SetMusicVolume(music, musicFade * musicVolume);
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

    for (auto& entry : loops)
    {
        if (entry.second.stream.frameCount > 0)
        {
            UnloadMusicStream(entry.second.stream);
        }
    }
    loops.clear();
    streamFiles.clear();   // después de cerrar los streams que los usan

    currentMusic.clear();
    requestedMusic.clear();
    musicFade = 0.0f;
}
