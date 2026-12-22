#pragma once

#include <raylib.h>
#include <string>
#include <unordered_map>

// Gestor de audio. Las rutas son relativas a assets/sounds/ (p. ej.
// "ui/hover.wav"). Si no hay dispositivo de audio o falta un archivo, avisa
// por log y el juego sigue sin ese sonido.
class AudioManager
{
    public:
        static AudioManager& Get();

        AudioManager(const AudioManager&) = delete;
        AudioManager& operator=(const AudioManager&) = delete;

        void PlaySfx(const char* path, float volume = 1.0f, float pitch = 1.0f);

        // Elige una variante al azar: ("player/hurt", 3) reproduce
        // player/hurt_1.wav, player/hurt_2.wav o player/hurt_3.wav.
        void PlaySfxVariant(const char* basePath, int variants);

        // Libera todos los sonidos. Llamar antes de CloseAudioDevice().
        void UnloadAll();

    private:
        AudioManager() = default;
        ~AudioManager() = default;

        Sound& GetSound(const std::string& path);

        // Clave: path. Los que no se pudieron cargar se guardan vacíos
        // (frameCount 0) para no reintentarlo ni repetir el aviso.
        std::unordered_map<std::string, Sound> sounds;
};
