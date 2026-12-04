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

    int groundGrassDepth = 16;
};
class Map
{
private:
    int screenWidth;
    int screenHeight;
    MapConfig config;

    std::vector<SpawnBase> spawnBases;

    //Islas flotantes en el cielo
     std::vector<Rectangle> islands;
    // Cuántas de esas islas son capas de la mega isla.
    int megaLayerCount = 0;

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

    // Carga y descarga de las imágenes de suelo
    void loadGroundImages();
    void unloadGroundImages();

    // Muestreo del terreno con los assets
    int findSurfaceY(int x, int maxY) const;
    Color sampleGroundColor(int x, int y, int surfaceY) const;

    // Generación y actualización de la textura
    void updateTerrainTexture();

    void generateIslands();
    void drawIslands() const; 

    void drawWater() const;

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

    // Actualización y Eventos
    void update(int currentRound);
    void draw() const;

    // Métodos de Física y Colisión para Jugadores y Proyectiles
    bool checkCollision(Rectangle entity) const;
    int getGroundYAt(float x, float feetY) const;
    int getWaterTopY() const;
    void destroyTerrainAt(Vector2 impactPoint, float radius);
    bool checkCollisionProjectile(Vector2 center, float radius) const;

    // Getters por referencia constante
    const std::vector<SpawnBase>& getSpawnBases() const;

    void unloadTerrain();
};