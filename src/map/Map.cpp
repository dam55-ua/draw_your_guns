#include "Map.hpp"
#include <ResourceManager.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    // Suma tres ondas de distinta velocidad para deformar el terreno.
    // Devuelve un valor aproximado entre -1 y 1.
    float TerrainWave(float x, int seed)
    {
        // Desplaza las ondas según la semilla
        const float phase = static_cast<float>(seed) * 0.01f;

        // La suma de las tres ondas:
        //  - 0.035 con peso 0.55: subidas y bajadas grandes (montañas).
        //  - 0.081 con peso 0.30: colinas medianas.
        //  - 0.190 con peso 0.15: detalles finos (rugosidad).
        return
            std::sin(x * 0.035f + phase) * 0.55f +
            std::sin(x * 0.081f + phase * 2.3f) * 0.30f +
            std::sin(x * 0.190f + phase * 4.1f) * 0.15f;
    }
}

Map::Map(int screenWidth, int screenHeight, MapConfig config)
{
    this->screenWidth = screenWidth;
    this->screenHeight = screenHeight;
    this->config = config;
}

bool Map::isInsideSpawnBase(float x) const
{
    for (const SpawnBase& base : spawnBases)
    {
        const Rectangle rect = base.getBase();
        if (x >= rect.x && x <= rect.x + rect.width)
            return true;
    }
    return false;
}

// Crea el perfil del terreno: zonas planas en los spawns y
// alturas aleatorias entre ellas.
TerrainProfile Map::buildTerrainProfile() const
{
    TerrainProfile profile;

    // Bases de spawn
    for (const SpawnBase& base : spawnBases)
    {
        const Rectangle rect = base.getBase();
        profile.addFlatSection(rect.x, rect.x + rect.width, config.baseHeightPercent);
    }

    // Anclas alternas: una alta (montaña) y otra baja (valle).
    // Así casi todos los mapas tienen desniveles grandes.
    for (int i = 1; i < config.terrainAnchorCount - 1; ++i)
    {
        float x = static_cast<float>(
            i * screenWidth / (config.terrainAnchorCount - 1)
        );

        x += GetRandomValue(-30, 30);

        if (isInsideSpawnBase(x))
        {
            continue;
        }

        int heightPercent = 0;

        if (i % 3 == 0)
        {
            // Pico alto.
            heightPercent = GetRandomValue(
                config.maxHeightPercent - 20,
                config.maxHeightPercent
            );
        }
        else if (i % 3 == 1)
        {
            // Valle bajo.
            heightPercent = GetRandomValue(
                config.minHeightPercent,
                config.minHeightPercent + 20
            );
        }
        else
        {
            // Altura intermedia aleatoria.
            heightPercent = GetRandomValue(
                config.minHeightPercent,
                config.maxHeightPercent
            );
        }

        profile.addAnchor(x, heightPercent);
    }

    profile.sortAnchors();
    return profile;
}

void Map::generateSpawnBases()
{
    spawnBases.clear();

    const float baseWidth = screenWidth * config.baseWidthPercent / 100;
    const float baseSurfaceY =
        screenHeight - screenHeight * config.baseHeightPercent / 100;
    const float grassHeight = static_cast<float>(config.grassHeight);

    SpawnBase base1;
    base1.setBase({ 0.0f, baseSurfaceY, baseWidth, grassHeight });

    SpawnBase base2;
    base2.setBase({
        screenWidth - baseWidth,
        baseSurfaceY,
        baseWidth,
        grassHeight
    });

    spawnBases.push_back(base1);
    spawnBases.push_back(base2);
}

// Crea islas flotantes repartidas por la zona alta del mapa.
// Se permite que se solapen entre ellas.
// Crea islas flotantes repartidas por la zona alta del mapa.
// El ancho se divide en franjas, una por isla, para que no se amontonen.
// Crea islas flotantes: una mega isla con cuerpo y barras pequeñas
// repartidas por el ancho. Se permite algún solape.
void Map::generateIslands()
{
    islands.clear();
    megaLayerCount = 0;

    // Zona de cielo donde pueden aparecer las islas.
    const int minY = screenHeight * 8 / 100;
    const int maxY = screenHeight * 40 / 100;

    // 1. Mega isla: varias capas para darle cuerpo.
    const int megaWidth = screenWidth * GetRandomValue(22, 30) / 100;
    const int layerCount = 5;
    const int layerHeight = 12;
    const int megaHeight = layerCount * layerHeight;

    int megaX = screenWidth / 2 - megaWidth / 2;
    megaX += GetRandomValue(-50, 50);

    if (megaX < 0)
    {
        megaX = 0;
    }

    if (megaX + megaWidth > screenWidth)
    {
        megaX = screenWidth - megaWidth;
    }

    const int megaY = minY + (maxY - minY) / 2;

    // Rectángulo que engloba toda la mega isla.
    // Sirve para que las barras pequeñas no se le metan dentro.
    const Rectangle mega = {
        static_cast<float>(megaX),
        static_cast<float>(megaY),
        static_cast<float>(megaWidth),
        static_cast<float>(megaHeight)
    };

    // Capas: cada una más estrecha y centrada, como una roca.
    int layerWidth = megaWidth;
    int layerX = megaX;

    for (int i = 0; i < layerCount; ++i)
    {
        const int layerY = megaY + i * layerHeight;

        islands.push_back({
            static_cast<float>(layerX),
            static_cast<float>(layerY),
            static_cast<float>(layerWidth),
            static_cast<float>(layerHeight)
        });

        ++megaLayerCount;

        // La siguiente capa es más estrecha y va centrada.
        layerWidth = layerWidth * 75 / 100;
        layerX = megaX + (megaWidth - layerWidth) / 2;
    }

    // 2. Barras pequeñas repartidas en franjas.
    const int smallCount = GetRandomValue(6, 9);
    const int slotWidth = screenWidth / smallCount;
    const int margin = 6;

    for (int i = 0; i < smallCount; ++i)
    {
        // Ancho entre el 6% y el 14% de la pantalla.
        int width = GetRandomValue(
            screenWidth * 6 / 100,
            screenWidth * 14 / 100
        );

        // Nunca más ancha que su franja.
        if (width > slotWidth - margin * 2)
        {
            width = slotWidth - margin * 2;
        }

        const int height = GetRandomValue(12, 18);

        // X aleatoria dentro de su franja.
        const int slotStartX = i * slotWidth;
        const int x = GetRandomValue(
            slotStartX + margin,
            slotStartX + slotWidth - width - margin
        );

        int y = GetRandomValue(minY, maxY);

        // Si la barra cae sobre la mega, la subimos por encima.
        const bool overMegaX =
            (x + width > mega.x) && (x < mega.x + mega.width);

        if (overMegaX)
        {
            y = megaY - height - 24;

            // Si no cabe arriba, la ponemos debajo.
            if (y < minY)
            {
                y = megaY + megaHeight + 24;
            }
        }

        islands.push_back({
            static_cast<float>(x),
            static_cast<float>(y),
            static_cast<float>(width),
            static_cast<float>(height)
        });
    }
}


// Genera el mapa completo:
// 1. coloca las bases de spawn,
// 2. calcula la altura de cada columna,
// 3. carga los assets,
// 4. crea la máscara de colisión,
// 5. pinta la textura.
void Map::generateTerrain()
{
    generateSpawnBases();
    generateHeightmap();
    generateIslands();
    loadGroundImages();
    buildTerrainMask();
    updateTerrainTexture();
}

// Calcula una altura (Y de la superficie) para cada columna de píxeles.
void Map::generateHeightmap()
{
    screenWidth = GetScreenWidth();
    screenHeight = GetScreenHeight();

    baseSurface.assign(screenWidth, screenHeight);

    const TerrainProfile profile = buildTerrainProfile();
    const int seed = GetRandomValue(0, 1000000);

    // 1. Altura base: anclas grandes + ondas suaves.
    for (int x = 0; x < screenWidth; ++x)
    {
        int heightPercent = profile.samplePercent(
            static_cast<float>(x)
        );

        const float wave = TerrainWave(
            static_cast<float>(x),
            seed
        );

        heightPercent += static_cast<int>(wave * 12.0f);

        // 2. Algunas zonas se convierten en terrazas.
        const float terraceWave = TerrainWave(
            static_cast<float>(x) * 0.35f,
            seed + 777
        );

        if (terraceWave > 0.15f)
        {
            const int step = 6;
            heightPercent = (heightPercent / step) * step;
        }

        // 3. Limitar al rango permitido.
        if (heightPercent < config.minHeightPercent)
        {
            heightPercent = config.minHeightPercent;
        }

        if (heightPercent > config.maxHeightPercent)
        {
            heightPercent = config.maxHeightPercent;
        }

        const int height = screenHeight * heightPercent / 100;
        baseSurface[x] = screenHeight - height;
    }

    // 4. Suavizado final.
    int blurRadius = config.terrainBlurRadius;

    if (blurRadius < 0)
    {
        blurRadius = 0;
    }

    std::vector<int> smoothed(screenWidth, screenHeight);

    for (int x = 0; x < screenWidth; ++x)
    {
        int sum = 0;
        int count = 0;

        for (int offset = -blurRadius; offset <= blurRadius; ++offset)
        {
            const int sx = x + offset;

            if (sx >= 0 && sx < screenWidth)
            {
                sum += baseSurface[sx];
                ++count;
            }
        }

        if (count > 0)
        {
            smoothed[x] = sum / count;
        }
        else
        {
            smoothed[x] = baseSurface[x];
        }
    }

    // 5. Las bases de spawn quedan planas.
    const int baseSurfaceY =
        screenHeight - screenHeight * config.baseHeightPercent / 100;

    for (int x = 0; x < screenWidth; ++x)
    {
        if (isInsideSpawnBase(static_cast<float>(x)))
        {
            baseSurface[x] = baseSurfaceY;
        }
        else
        {
            baseSurface[x] = smoothed[x];
        }
    }
}

void Map::update(int currentRound)
{
    (void)currentRound;
}

void Map::draw() const
{
    if (terrainTexture.id != 0)
    {
        DrawTexture(terrainTexture, 0, 0, WHITE);
    }

    drawWater();
    drawIslands();

    for (const SpawnBase& base : spawnBases)
    {
        base.draw();
    }
}

void Map::drawWater() const
{
    const int waterTop = getWaterTopY();
    const int waterHeight = screenHeight - waterTop;

    DrawRectangle(0, waterTop, screenWidth, waterHeight, BLUE);
    DrawRectangle(0, waterTop, screenWidth, 2, SKYBLUE);
}

// Dibuja las islas con el mismo estilo roca + hierba del terreno.
void Map::drawIslands() const
{
    for (const Rectangle& island : islands)
    {
        DrawRectangleRec(island, DARKBROWN);

        // Franja verde en la superficie, como el terreno.
        DrawRectangle(
            static_cast<int>(island.x),
            static_cast<int>(island.y),
            static_cast<int>(island.width),
            5,
            GREEN
        );
    }
}

// Devuelve la Y del suelo que hay bajo los pies del jugador.
// Mira el terreno y también las islas flotantes.
int Map::getGroundYAt(float x, float feetY) const
{
    const int pixelX = static_cast<int>(std::floor(x));

    if (pixelX < 0 || pixelX >= screenWidth)
    {
        return screenHeight;
    }

    const int startY = std::max(
        0,
        static_cast<int>(std::floor(feetY)) - 1
    );

    // 1. Suelo del terreno.
    int groundY = screenHeight;

    for (int y = startY; y < screenHeight; ++y)
    {
        if (isSolid(pixelX, y))
        {
            groundY = y;
            break;
        }
    }

    // 2. Si hay una isla más arriba, esa manda.
    for (const Rectangle& island : islands)
    {
        if (x < island.x || x > island.x + island.width)
        {
            continue;
        }

        const int islandTop = static_cast<int>(island.y);

        if (islandTop >= startY && islandTop < groundY)
        {
            groundY = islandTop;
        }
    }

    return groundY;
}

int Map::getWaterTopY() const
{
    const int waterHeight = std::max(
        1,
        screenHeight * config.waterHeightPercent / 100
    );

    return screenHeight - waterHeight;
}

bool Map::checkCollision(Rectangle entity) const
{
    if (terrainMask.empty())
    {
        return false;
    }

    const int minX = std::max(
        0,
        static_cast<int>(std::floor(entity.x))
    );

    const int maxX = std::min(
        screenWidth - 1,
        static_cast<int>(std::ceil(entity.x + entity.width)) - 1
    );

    const int minY = std::max(
        0,
        static_cast<int>(std::floor(entity.y))
    );

    const int maxY = std::min(
        screenHeight - 1,
        static_cast<int>(std::ceil(entity.y + entity.height)) - 1
    );

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            if (isSolid(x, y))
            {
                return true;
            }
        }
    }

    for (const Rectangle& island : islands)
    {
        if (CheckCollisionRecs(entity, island))
        {
            return true;
        }
    }

    return false;
}

bool Map::checkCollisionProjectile(Vector2 center, float radius) const
{
    if (terrainMask.empty() || radius <= 0.0f)
    {
        return false;
    }

    const int minX = std::max(
        0,
        static_cast<int>(std::floor(center.x - radius))
    );

    const int maxX = std::min(
        screenWidth - 1,
        static_cast<int>(std::ceil(center.x + radius))
    );

    const int minY = std::max(
        0,
        static_cast<int>(std::floor(center.y - radius))
    );

    const int maxY = std::min(
        screenHeight - 1,
        static_cast<int>(std::ceil(center.y + radius))
    );

    const float radiusSquared = radius * radius;

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            if (!isSolid(x, y))
            {
                continue;
            }

            const float dx = x - center.x;
            const float dy = y - center.y;

            if (dx * dx + dy * dy <= radiusSquared)
            {
                return true;
            }
        }
    }


    for (const Rectangle& island : islands)
    {
        if (CheckCollisionCircleRec(center, radius, island))
        {
            return true;
        }
    }

    return false;
}

// Borra todos los píxeles sólidos dentro del círculo de la explosión.
void Map::destroyTerrainAt(Vector2 impactPoint, float radius)
{
    if (radius <= 0.0f || terrainMask.empty())
    {
        return;
    }

    const int waterTopY = getWaterTopY();

    const int minX = std::max(
        0,
        static_cast<int>(std::floor(impactPoint.x - radius))
    );

    const int maxX = std::min(
        screenWidth - 1,
        static_cast<int>(std::ceil(impactPoint.x + radius))
    );

    const int minY = std::max(
        0,
        static_cast<int>(std::floor(impactPoint.y - radius))
    );

    const int maxY = std::min(
        waterTopY - 1,
        static_cast<int>(std::ceil(impactPoint.y + radius))
    );

    const float radiusSquared = radius * radius;

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            const float dx = x - impactPoint.x;
            const float dy = y - impactPoint.y;

            if (dx * dx + dy * dy <= radiusSquared)
            {
                terrainMask[y * screenWidth + x] = 0;
            }
        }
    }

    // Rehacemos la textura completa. Es más simple y en un juego
    // por turnos no supone un problema de rendimiento.
    updateTerrainTexture();
}

const std::vector<SpawnBase>& Map::getSpawnBases() const
{
    return spawnBases;
}

bool Map::isSolid(int x, int y) const
{
    if (x < 0 || x >= screenWidth ||
        y < 0 || y >= screenHeight)
    {
        return false;
    }

    if (terrainMask.empty())
    {
        return false;
    }

    return terrainMask[y * screenWidth + x] != 0;
}

// Convierte la altura del terreno en una máscara de píxeles sólidos.
// 1 = hay terreno, 0 = hay aire.
void Map::buildTerrainMask()
{
    terrainMask.assign(screenWidth * screenHeight, 0);

    const int waterTopY = getWaterTopY();

    for (int x = 0; x < screenWidth; ++x)
    {
        int startY = screenHeight;

        if (x < static_cast<int>(baseSurface.size()))
        {
            startY = baseSurface[x];
        }

        for (int y = startY; y < waterTopY; ++y)
        {
            if (y >= 0 && y < screenHeight)
            {
                terrainMask[y * screenWidth + x] = 1;
            }
        }
    }
}

// Carga los dos assets de suelo como imágenes de CPU.
// Usamos LoadImageFromTexture para poder leer sus píxeles.
void Map::loadGroundImages()
{
    unloadGroundImages();

    Texture2D grass = ResourceManager::Get().GetTexture(
        "assets/sprites/structures/ground_grass.png"
    );

    if (grass.id != 0)
    {
        groundGrassImage = LoadImageFromTexture(grass);
    }

    Texture2D fill = ResourceManager::Get().GetTexture(
        "assets/sprites/structures/ground_fill.png"
    );

    if (fill.id != 0)
    {
        groundFillImage = LoadImageFromTexture(fill);
    }

}

// Libera las imágenes de suelo cuando ya no se necesitan.
void Map::unloadGroundImages()
{
    if (groundGrassImage.data != nullptr)
    {
        UnloadImage(groundGrassImage);
        groundGrassImage = {};
    }

    if (groundFillImage.data != nullptr)
    {
        UnloadImage(groundFillImage);
        groundFillImage = {};
    }
}

// Busca la primera fila sólida de una columna.
// Devuelve screenHeight si no hay terreno en esa columna.
int Map::findSurfaceY(int x, int maxY) const
{
    if (x < 0 || x >= screenWidth)
    {
        return screenHeight;
    }

    const int limit = std::min(maxY, screenHeight - 1);

    for (int y = 0; y <= limit; ++y)
    {
        if (isSolid(x, y))
        {
            return y;
        }
    }

    return screenHeight;
}

// Elige el color de un píxel sólido del terreno.
// - Los primeros píxeles desde la superficie usan el césped.
// - El resto usa la textura de tierra.
// - Si la superficie fue destruida, no se pinta césped.
Color Map::sampleGroundColor(int x, int y, int surfaceY) const
{
    const int depth = y - surfaceY;

    int grassDepth = config.groundGrassDepth;

    if (grassDepth < 1)
    {
        grassDepth = 1;
    }

    bool originalSurface = true;

    if (!baseSurface.empty() &&
        x < static_cast<int>(baseSurface.size()))
    {
        if (surfaceY != baseSurface[x])
        {
            originalSurface = false;
        }
    }

    // Capa de césped.
    if (originalSurface &&
        groundGrassImage.data != nullptr &&
        depth < grassDepth)
    {
        // La parte superior del asset es transparente; usamos su banda sólida.
        const int grassTop = groundGrassImage.height * 22 / 100;
        const int grassBottom = groundGrassImage.height;
        const int usableHeight = grassBottom - grassTop;

        const int sx = x % groundGrassImage.width;
        const int sy = grassTop +
            depth * usableHeight / grassDepth;

        Color color = GetImageColor(groundGrassImage, sx, sy);
        color.a = 255;
        return color;
    }

    // Relleno de tierra.
    if (groundFillImage.data != nullptr)
    {
        const int sx = x % groundFillImage.width;
        const int sy = y % groundFillImage.height;

        Color color = GetImageColor(groundFillImage, sx, sy);

        if (color.a > 0)
        {
            color.a = 255;
            return color;
        }
    }

    // Colores de emergencia si no se han cargado los assets.
    if (depth < grassDepth)
    {
        return GREEN;
    }

    return BROWN;
}

// Crea la imagen completa del terreno y la sube a la GPU.
// Solo se pinta donde la máscara dice que hay terreno sólido.
void Map::updateTerrainTexture()
{
    if (terrainImage.data != nullptr)
    {
        UnloadImage(terrainImage);
        terrainImage = {};
    }

    terrainImage = GenImageColor(screenWidth, screenHeight, BLANK);

    Color* pixels = static_cast<Color*>(terrainImage.data);

    // Altura de la superficie de cada columna.
    std::vector<int> surface(screenWidth, screenHeight);

    for (int x = 0; x < screenWidth; ++x)
    {
        surface[x] = findSurfaceY(x, screenHeight - 1);
    }

    for (int y = 0; y < screenHeight; ++y)
    {
        for (int x = 0; x < screenWidth; ++x)
        {
            if (isSolid(x, y))
            {
                pixels[y * screenWidth + x] =
                    sampleGroundColor(x, y, surface[x]);
            }
        }
    }

    if (terrainTexture.id != 0)
    {
        UnloadTexture(terrainTexture);
    }

    terrainTexture = LoadTextureFromImage(terrainImage);
}

void Map::unloadTerrain()
{
    unloadGroundImages();

    if (terrainTexture.id != 0)
    {
        UnloadTexture(terrainTexture);
        terrainTexture = {};
    }

    if (terrainImage.data != nullptr)
    {
        UnloadImage(terrainImage);
        terrainImage = {};
    }
}

Map::~Map()
{
    unloadTerrain();
}