#include "ResourceManager.hpp"
#include <vector>

// DATA_DIR se define al compilar (p. ej. -DDATA_DIR=\"/app/share/draw_your_guns/\")
// para que el juego instalado encuentre sus assets.
#ifndef DATA_DIR
#define DATA_DIR ""
#endif

// Elige el directorio base de los assets, en este orden:
//   1. DATA_DIR (ruta de instalación definida al compilar).
//   2. Directorio del ejecutable (ejecutar desde el repositorio).
//   3. Directorio actual (comportamiento antiguo).
ResourceManager::ResourceManager()
{
    const std::string candidates[] = {
        DATA_DIR,
        GetApplicationDirectory(),
        ""
    };

    for (const std::string& candidate : candidates)
    {
        std::string dir = candidate;
        if (!dir.empty() && dir.back() != '/')
        {
            dir += '/';
        }

        if (DirectoryExists((dir + "assets").c_str()))
        {
            basePath = dir;
            TraceLog(LOG_INFO, "ResourceManager: assets en '%sassets'",
                     basePath.c_str());
            return;
        }
    }

    TraceLog(LOG_WARNING,
             "ResourceManager: no se encontró el directorio de assets");
}

std::string ResourceManager::Resolve(const std::string& path) const
{
    return basePath + path;
}

//Devuelve una instancia de Manager
ResourceManager& ResourceManager::Get()
{
    static ResourceManager instance;
    return instance;
}

Texture2D ResourceManager::GetTexture(const std::string& path, bool smooth)
{
    auto it = textures.find(path);
    if (it != textures.end())//No ha llegado al final, por lo que ha encontrado
    {
        return it->second;
    }

    //Si no encuentra, lo guarda
    Texture2D texture = LoadTexture(Resolve(path).c_str());

    if (texture.id == 0)
    {
        TraceLog(LOG_WARNING,
                 "ResourceManager: no se pudo cargar la textura %s",
                 path.c_str());
    }
    else if (smooth)
    {
        GenTextureMipmaps(&texture);
        SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
    }

    textures[path] = texture;
    return texture;
}

//Misma lógica que texture
Font ResourceManager::GetFont(const std::string& path, int size)
{
    const std::string key = path + ":" + std::to_string(size);

    auto it = fonts.find(key);
    if (it != fonts.end())
    {
        return it->second;
    }

    // ASCII y Latin-1 (tildes, eñe, ¿ y ¡): por defecto raylib solo carga ASCII.
    std::vector<int> codepoints;
    for (int c = 32; c <= 126; ++c)  codepoints.push_back(c);
    for (int c = 161; c <= 255; ++c) codepoints.push_back(c);

    Font font = LoadFontEx(Resolve(path).c_str(), size, codepoints.data(),
                           static_cast<int>(codepoints.size()));

    if (font.texture.id == 0)
    {
        TraceLog(LOG_WARNING,
                 "ResourceManager: no se pudo cargar la fuente %s",
                 path.c_str());
        font = GetFontDefault();
    }

    fonts[key] = font;
    return font;
}

// Libera todas las texturas y fuentes cargadas y vacía las cachés.
void ResourceManager::UnloadAll()
{
    for (auto& entry : textures)
    {
        if (entry.second.id > 0)
        {
            UnloadTexture(entry.second);
        }
    }
    textures.clear();

    const Font defaultFont = GetFontDefault();

    for (auto& entry : fonts)
    {
        if (entry.second.texture.id != 0 &&
            entry.second.texture.id != defaultFont.texture.id)
        {
            UnloadFont(entry.second);
        }
    }
    fonts.clear();
}
