#include <I18N.hpp>
#include <raylib.h>
#include <clocale>
#include <string>

namespace
{
    // De momento buscamos los .mo en <carpeta del ejecutable>/locale.
    // Cuando empaquetemos añadiremos la ruta instalada (/usr/share/locale, etc.).
    std::string GetLocaleDir()
    {
        std::string dir = GetApplicationDirectory();
        if (!dir.empty() && dir.back() != '/')
            dir += '/';
        return dir + "locale";
    }
}

void I18N::Init()
{
    std::setlocale(LC_ALL, "");

    const std::string localeDir = GetLocaleDir();
    bindtextdomain("draw_your_guns", localeDir.c_str());
    bind_textdomain_codeset("draw_your_guns", "UTF-8");
    textdomain("draw_your_guns");
}