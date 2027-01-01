#include <I18N.hpp>
#include <ResourceManager.hpp>
#include <raylib.h>
#include <clocale>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
    LanguagePreference currentPreference = LanguagePreference::English;

    std::string GetLocaleDir()
    {
        // Assets del juego: <base>/assets/locales/...
        const std::string assetsLocales = ResourceManager::Get().GetBasePath() + "assets/locales";
        if (DirectoryExists(assetsLocales.c_str()))
            return assetsLocales;

        // Desarrollo: <carpeta del ejecutable>/locale/...
        std::string dir = GetApplicationDirectory();
        if (!dir.empty() && dir.back() != '/' && dir.back() != '\\')
            dir += '/';
        return dir + "locale";
    }

    LanguagePreference GetSystemLanguage()
    {
        const char* value = std::getenv("LANGUAGE");
#ifndef _WIN32
        if (value == nullptr || value[0] == '\0')
            value = std::setlocale(LC_MESSAGES, nullptr);
#else
        if (value == nullptr || value[0] == '\0')
            value = std::setlocale(LC_CTYPE, nullptr);
#endif
        if (value == nullptr) return LanguagePreference::English;
        if (std::strncmp(value, "es", 2) == 0 ||
            std::strncmp(value, "Spanish", 7) == 0 ||
            std::strncmp(value, "spanish", 7) == 0)
            return LanguagePreference::Spanish;
        return LanguagePreference::English;
    }

    void ApplyPreference(LanguagePreference pref)
    {
        currentPreference = pref;
        const bool spanish = (pref == LanguagePreference::Spanish);

#ifdef _WIN32
        _putenv_s("LANGUAGE", spanish ? "es_ES" : "en_US");
#else
        setenv("LANGUAGE", spanish ? "es_ES" : "en_US", 1);
        // En locale C gettext ignora LANGUAGE: fijamos LC_MESSAGES solo en ese caso.
        const char* current = std::setlocale(LC_MESSAGES, nullptr);
        const bool isC = current == nullptr ||
                         std::strcmp(current, "C") == 0 ||
                         std::strcmp(current, "POSIX") == 0 ||
                         std::strncmp(current, "C.", 2) == 0;
        if (isC)
            std::setlocale(LC_MESSAGES, spanish ? "es_ES.UTF-8" : "en_US.UTF-8");
#endif
        textdomain("draw_your_guns");
    }
}

void I18N_Init()
{
    std::setlocale(LC_ALL, "");
    bindtextdomain("draw_your_guns", GetLocaleDir().c_str());
    bind_textdomain_codeset("draw_your_guns", "UTF-8");
    textdomain("draw_your_guns");

    ApplyPreference(GetSystemLanguage());
}

LanguagePreference I18N_GetLanguagePreference()
{
    return currentPreference;
}

void I18N_SetLanguagePreference(LanguagePreference pref)
{
    ApplyPreference(pref);
}
