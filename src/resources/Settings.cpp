#include "Settings.hpp"
#include "AudioManager.hpp"
#include "I18N.hpp"
#include <raylib.h>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace
{
    std::string GetEnv(const char* name)
    {
        const char* value = std::getenv(name);
        return value != nullptr ? value : "";
    }

    std::string GetSettingsDir()
    {
#ifdef _WIN32
        const std::string base = GetEnv("APPDATA");
#else
        std::string base = GetEnv("XDG_CONFIG_HOME");
        if (base.empty() && !GetEnv("HOME").empty()) base = GetEnv("HOME") + "/.config";
#endif
        if (base.empty()) return GetApplicationDirectory();
        return base + "/draw_your_guns/";
    }

    std::string GetSettingsFile() { return GetSettingsDir() + "settings.cfg"; }

    // Los volúmenes se guardan como porcentaje entero.
    int ToPercent(float volume) { return static_cast<int>(std::lround(volume * 100.0f)); }
}

void Settings::Load()
{
    AudioManager& audio = AudioManager::Get();
    bool fullscreen = true;   // la primera vez, a pantalla completa

    std::ifstream file(GetSettingsFile());
    std::string line;

    while (std::getline(file, line))
    {
        // Cada línea es "clave=número". Las que no lo son se ignoran.
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) continue;

        const std::string key = line.substr(0, equals);
        std::string rawValue = line.substr(equals + 1);
        if (!rawValue.empty() && rawValue.back() == '\r') rawValue.pop_back();

        if (key == "language")
        {
            if (rawValue == "es")      I18N_SetLanguagePreference(LanguagePreference::Spanish);
            else if (rawValue == "en") I18N_SetLanguagePreference(LanguagePreference::English);
            continue;
        }

        std::istringstream text(rawValue);
        int value = 0;
        if (!(text >> value)) continue;

        // AudioManager limita los volúmenes a 0-100 %.
        if (key == "master_volume")     audio.SetMasterVolume(value / 100.0f);
        else if (key == "music_volume") audio.SetMusicVolume(value / 100.0f);
        else if (key == "sfx_volume")   audio.SetSfxVolume(value / 100.0f);
        else if (key == "muted")        audio.SetMuted(value != 0);
        else if (key == "fullscreen")   fullscreen = (value != 0);
    }

    if (fullscreen != IsWindowFullscreen()) ToggleFullscreen();
}

void Settings::Save()
{
    const std::string dir = GetSettingsDir();
    if (!DirectoryExists(dir.c_str())) MakeDirectory(dir.c_str());

    const AudioManager& audio = AudioManager::Get();
    const char* language = (I18N_GetLanguagePreference() == LanguagePreference::Spanish) ? "es" : "en";

    std::ofstream file(GetSettingsFile());

    file << "master_volume=" << ToPercent(audio.GetMasterVolume()) << '\n'
         << "music_volume=" << ToPercent(audio.GetMusicVolume()) << '\n'
         << "sfx_volume=" << ToPercent(audio.GetSfxVolume()) << '\n'
         << "muted=" << (audio.IsMuted() ? 1 : 0) << '\n'
         << "fullscreen=" << (IsWindowFullscreen() ? 1 : 0) << '\n'
         << "language=" << language << '\n';
    file.close();

    if (!file)
    {
        TraceLog(LOG_WARNING, "Settings: no se pudo guardar %s", GetSettingsFile().c_str());
    }
}
