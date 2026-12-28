#pragma once

#include <raylib.h>
#include <string>
#include <unordered_map>
#include <vector>

// Gestor de audio. Las rutas son relativas a assets/sounds/ (p. ej.
// "ui/hover.wav"). Si no hay dispositivo de audio o falta un archivo, avisa
// por log y el juego sigue sin ese sonido.
class AudioManager
{
    public:
        static AudioManager& Get();

        AudioManager(const AudioManager&) = delete;
        AudioManager& operator=(const AudioManager&) = delete;

        // Carga todo assets/sounds/ para no leer del disco durante el juego (en
        // WSL cada lectura para el juego varios ms). Llamar tras InitAudioDevice().
        void Preload();

        void PlaySfx(const char* path, float volume = 1.0f, float pitch = 1.0f);

        // Elige una variante al azar: ("player/hurt", 3) reproduce
        // player/hurt_1.wav, player/hurt_2.wav o player/hurt_3.wav.
        void PlaySfxVariant(const char* basePath, int variants);

        // Efectos que se repiten hasta pararlos (jetpack, cohete...). El id
        // distingue bucles que suenan a la vez, aunque usen el mismo archivo.
        // Si ese bucle ya suena no hace nada: se puede llamar en cada frame.
        void PlayLoop(const char* id, const char* path, float pitch = 1.0f);
        void StopLoop(const char* id);
        void StopAllLoops();   // al salir de la partida o pausarla

        // Cambia de pista: la actual baja hasta callarse y después entra la
        // nueva desde el principio, así que nunca suenan dos a la vez. Si ya es
        // la pista pedida no hace nada, por lo que se puede llamar sin
        // comprobarlo. loop = false para las que suenan una vez (victoria).
        void PlayMusic(const char* path, bool loop = true);

        // Volúmenes de 0 a 1. El general y el silencio afectan a todo; los
        // bucles cuentan como efectos. Llamar después de InitAudioDevice().
        void SetMasterVolume(float v);
        void SetMusicVolume(float v);
        void SetSfxVolume(float v);
        void SetMuted(bool value);

        float GetMasterVolume() const { return masterVolume; }
        float GetMusicVolume() const { return musicVolume; }
        float GetSfxVolume() const { return sfxVolume; }
        bool IsMuted() const { return muted; }

        // Avanza el fundido y el streaming de la música y los bucles. Llamar una vez por frame.
        void Update(float deltaTime);

        // Libera sonidos y música. Llamar antes de CloseAudioDevice().
        void UnloadAll();

    private:
        AudioManager() = default;
        ~AudioManager() = default;

        struct Loop
        {
            std::string path;
            Music stream;   // Music y no Sound: los Sound de raylib no se repiten
            float pitch = 1.0f;
        };

        void ApplyMasterVolume() const;

        Sound& GetSound(const std::string& path);
        Music& GetMusic(const std::string& path);
        Music LoadStream(const std::string& path);

        // Clave: path. Los que no se pudieron cargar se guardan vacíos
        // (frameCount 0) para no reintentarlo ni repetir el aviso.
        std::unordered_map<std::string, Sound> sounds;
        std::unordered_map<std::string, Music> tracks;
        std::unordered_map<std::string, Loop> loops;   // Clave: id

        // Archivos de la música y los bucles. raylib los va descodificando
        // mientras suenan, así que tienen que seguir en memoria.
        std::unordered_map<std::string, std::vector<unsigned char>> streamFiles;

        std::string currentMusic;    // la que suena ("" = ninguna)
        std::string requestedMusic;  // la última pedida con PlayMusic
        bool requestedLoop = true;
        float musicFade = 0.0f;      // 0 = en silencio, 1 = a su volumen

        float masterVolume = 1.0f;
        float musicVolume = 1.0f;
        float sfxVolume = 1.0f;
        bool muted = false;
};
