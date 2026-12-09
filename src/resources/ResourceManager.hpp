#pragma once

#include <raylib.h>
#include <string>
#include <unordered_map>

class ResourceManager
{
    public:
        static ResourceManager& Get();

        ResourceManager(const ResourceManager&) = delete;
        ResourceManager& operator=(const ResourceManager&) = delete;

        // smooth = true genera mipmaps y filtro trilinear al cargarla la
        // primera vez (para sprites que se dibujan mucho más pequeños que el PNG).
        Texture2D GetTexture(const std::string& path, bool smooth = false);
        Font GetFont(const std::string& path, int size);

        void UnloadAll();

        // Directorio base donde están los assets (termina en '/').
        const std::string& GetBasePath() const { return basePath; }

    private:
        ResourceManager();
        ~ResourceManager() = default;

        // Convierte una ruta relativa ("assets/...") en la ruta real en disco.
        std::string Resolve(const std::string& path) const;

        std::string basePath;

        std::unordered_map<std::string, Texture2D> textures; //Clave: path, Valor: Texture 
        std::unordered_map<std::string, Font> fonts; //Clave: path:tamaño, Valor: Font
};