#pragma once

#include <raylib.h>
#include <vector>
#include <cstdint>

#include "SpawnBase.hpp"
#include "TerrainProfile.hpp"

// Configuración del Mapa predeterminada
struct MapConfig
{
    int terrainAnchorCount = 12;
    int minHeightPercent = 15;
    int maxHeightPercent = 55;

    // Menos suavizado para que se noten más las irregularidades.
    int terrainBlurRadius = 6;

    int grassHeight = 8;
    int baseWidthPercent = 6;
    int baseHeightPercent = 25;
    int waterHeightPercent = 2;
    float waterRisePercent = 0.25f;

    int groundGrassDepth = 16;

    // Grosor de la hierba en las islas.
    int islandGrassDepth = 6;
};
class Map
{
private:
    int screenWidth;
    int screenHeight;
    MapConfig config;
    float waterRise = 0.0f;

    std::vector<SpawnBase> spawnBases;

    // Islas flotantes en el cielo.
    std::vector<Rectangle> islands;

    // Cuántas de esas islas son capas de la mega isla.
    int megaLayerCount = 0;

    // 1 = isla sólida, 0 = aire. Se destruye con las explosiones.
    std::vector<std::uint8_t> islandMask;

    // Textura generada de las islas flotantes.
    Image islandImage = {};
    Texture2D islandTexture = {};

    // Altura de la superficie del terreno para cada columna de píxeles.
    std::vector<int> baseSurface;

    TerrainProfile buildTerrainProfile() const;
    bool isInsideSpawnBase(float x) const;

    // 1 = terreno sólido, 0 = espacio vacío
    std::vector<std::uint8_t> terrainMask;

    // Representación visual del terreno
    Image terrainImage = {};
    Texture2D terrainTexture = {};

    // Imágenes de los assets de suelo
    Image groundGrassImage = {};
    Image groundFillImage = {};

    // Acceso al terreno por píxeles
    bool isSolid(int x, int y) const;
    void buildTerrainMask();

    // Acceso a las islas por píxeles
    bool isIslandSolid(int x, int y) const;
    void buildIslandMask();

    // Carga y descarga de las imágenes de suelo
    void loadGroundImages();
    void unloadGroundImages();

    // Muestreo del terreno con los assets
    int findSurfaceY(int x, int maxY) const;

    // Muestreo de los assets, compartido por terreno e islas.
    Color sampleGrassColor(int x, int depth, int grassDepth) const;
    Color sampleFillColor(int x, int y) const;

    // Generación y actualización de la textura
    void updateTerrainTexture();

    void generateIslands();
    void drawIslands() const;
    void updateIslandTexture();

    // Capa del agua: se dibuja una vez por frame y se pinta dos veces,
    // opaca detrás de todo y semitransparente encima de lo sumergido.
    RenderTexture2D waterLayer = {};

    void drawWater() const;
    void drawWaterDepthShade(float shadeTop) const;
    void drawWaterLayer(unsigned char alpha) const;

public:
    Map(
        int screenWidth,
        int screenHeight,
        MapConfig config = MapConfig()
    );
    ~Map();

    void generateSpawnBases();

    // Generación
    void generateTerrain();
    void generateHeightmap();

    // Dibujo
    // Antes de BeginDrawing: dibuja el agua de este frame en su capa.
    void updateWaterLayer();
    // Terreno, agua opaca, islas y bases.
    void draw() const;
    // Agua semitransparente encima de lo dibujado después de draw()
    // (estructuras, jugadores...), para que lo sumergido se vea a través.
    void drawWaterOverlay() const;

    // Métodos de Física y Colisión para Jugadores y Proyectiles
    bool checkCollision(Rectangle entity) const;
    int getGroundYAt(float x, float feetY) const;
    int getWaterTopY() const;
    float waterRiseForRound(int round, int startRound) const;
    void raiseWater(float pixels);
    void destroyTerrainAt(Vector2 impactPoint, float radius);
    bool checkCollisionProjectile(Vector2 center, float radius) const;
    // Normal media de la superficie sólida más cercana (para los rebotes de la granada).
    Vector2 getCollisionNormal(Vector2 center, float radius) const;

    // Getters por referencia constante
    const std::vector<SpawnBase>& getSpawnBases() const;

    void unloadTerrain();
};