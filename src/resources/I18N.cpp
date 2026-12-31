#include <I18N.hpp>
#include <ResourceManager.hpp>
#include <raylib.h>
#include <clocale>
#include <string>

namespace
{
    std::string WithTrailingSlash(std::string dir)
    {
        if (!dir.empty() && dir.back() != '/' && dir.back() != '\\')
            dir += '/';
        return dir;
    }

    std::string GetLocaleDir()
    {
        const std::string assetsLocales = ResourceManager::Get().GetBasePath() + "assets/locales";
        if (DirectoryExists(assetsLocales.c_str()))
            return assetsLocales;

        // Para qeu funcione con make o CMake
        return WithTrailingSlash(GetApplicationDirectory()) + "locale";
    }
}

void I18N_Init()
{
    std::setlocale(LC_ALL, "");

    const std::string localeDir = GetLocaleDir();
    bindtextdomain("draw_your_guns", localeDir.c_str());
    bind_textdomain_codeset("draw_your_guns", "UTF-8");
    textdomain("draw_your_guns");
}