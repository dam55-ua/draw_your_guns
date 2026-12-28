#include "Map.hpp"
#include <ResourceManager.hpp>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    // Sprites del agua: superficie con olas y cuerpo que se repite en vertical.
    constexpr const char* WATER_SURFACE_SPRITE = "assets/sprites/events/agua.png";
    constexpr const char* WATER_BODY_SPRITE = "assets/sprites/events/agua_varias_olas.png";

    // Escala con la que se dibujan ambos sprites (512 px de ancho -> ~205 px).
    constexpr float WATER_SCALE = 0.4f;
    // Primera fila de agua.png que es opaca en todas las columnas.
    constexpr float WATER_SURFACE_OPAQUE_ROW = 46.0f;
    // Fila de agua.png donde el degradado coincide con el azul superior
    // de agua_varias_olas.png; la superficie se corta ahí.
    constexpr float WATER_SURFACE_SRC_HEIGHT = 128.0f;
    // agua_varias_olas.png tiene bandas de 128 px que empiezan en la fila 16
    // (16, 144, 272, 400). Cada banda empieza con el mismo azul claro con el
    // que acaba la superficie, así que se pueden cortar y apilar sin costura.
    // Se usan las tres bandas enteras (la cuarta cruza el borde del sprite).
    constexpr float WATER_BAND_FIRST_ROW = 16.0f;
    constexpr float WATER_BAND_SRC_HEIGHT = 128.0f;
    constexpr int WATER_BAND_COUNT = 3;

    // Velocidad de desplazamiento (px/s). Cada banda del cuerpo va más lenta
    // que la de encima (parallax): WATER_BODY_SPEED * WATER_BAND_SLOWDOWN^i.
    constexpr float WATER_SURFACE_SPEED = 20.0f;
    constexpr float WATER_BODY_SPEED = 14.0f;
    constexpr float WATER_BAND_SLOWDOWN = 0.8f;
    // Desfase horizontal de cada banda (fracción áurea): así las olas de
    // bandas vecinas no quedan alineadas en columna.
    constexpr float WATER_BAND_PHASE_STEP = 0.618034f;

    // Oscurecimiento por profundidad: un azul marino que va de transparente
    // bajo la superficie hasta WATER_DEPTH_MAX_ALPHA a WATER_DEPTH_FULL de
    // la altura de pantalla por debajo. Depende de la profundidad real,
    // así que con poca agua apenas se oscurece.
    constexpr Color WATER_DEPTH_COLOR = {8, 24, 52, 255};
    constexpr float WATER_DEPTH_MAX_ALPHA = 150.0f;
    constexpr float WATER_DEPTH_FULL = 0.45f;

    // Opacidad del agua que se pinta encima de lo sumergido (islas,
    // estructuras, jugadores...): se ve a través, pero teñido de agua.
    constexpr unsigned char WATER_OVERLAY_ALPHA = 165;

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

    // Comprueba si una máscara tiene un píxel sólido en (x, y).
    bool IsMaskSolid(
        const std::vector<std::uint8_t>& mask,
        int width,
        int height,
        int x,
        int y)
    {
        if (x < 0 || x >= width || y < 0 || y >= height)
        {
            return false;
        }

        if (mask.empty())
        {
            return false;
        }

        return mask[y * width + x] != 0;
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

// Crea una mega isla en el centro y barras pequeñas a sus lados.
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

    // 2. Barras pequeñas a los lados de la mega isla.
    const int perSide = GetRandomValue(3, 4);
    const int margin = 6;

    // Hueco para que las barras no parezcan pegadas a la mega.
    const int sideGap = 20;

    for (int side = 0; side < 2; ++side)
    {
        // Lado izquierdo: desde el borde hasta la mega.
        // Lado derecho: desde el final de la mega hasta el borde.
        int fromX = 0;
        int toX = megaX - sideGap;

        if (side == 1)
        {
            fromX = static_cast<int>(mega.x + mega.width) + sideGap;
            toX = screenWidth;
        }

        const int space = toX - fromX;

        if (space <= margin * 4)
        {
            continue;
        }

        const int slotWidth = space / perSide;

        for (int i = 0; i < perSide; ++i)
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

            if (width < 10)
            {
                continue;
            }

            const int height = GetRandomValue(12, 18);

            // X aleatoria dentro de su franja.
            const int slotStartX = fromX + i * slotWidth;
            const int x = GetRandomValue(
                slotStartX + margin,
                slotStartX + slotWidth - width - margin
            );

            const int y = GetRandomValue(minY, maxY);

            islands.push_back({
                static_cast<float>(x),
                static_cast<float>(y),
                static_cast<float>(width),
                static_cast<float>(height)
            });
        }
    }
}


// Genera el mapa completo:
// 1. coloca las bases de spawn,
// 2. calcula la altura de cada columna,
// 3. crea las islas y sus colisiones,
// 4. carga los assets,
// 5. pinta las texturas.
void Map::generateTerrain()
{
    waterRise = 0.0f;
    screenWidth = GetScreenWidth();
    screenHeight = GetScreenHeight();

    generateSpawnBases();
    generateHeightmap();
    generateIslands();
    buildIslandMask();
    loadGroundImages();
    buildTerrainMask();
    updateTerrainTexture();
    updateIslandTexture();
}

// Convierte las islas en una máscara de píxeles sólidos.
void Map::buildIslandMask()
{
    islandMask.assign(screenWidth * screenHeight, 0);

    for (const Rectangle& island : islands)
    {
        const int minX = std::max(0, static_cast<int>(island.x));
        const int maxX = std::min(
            screenWidth - 1,
            static_cast<int>(island.x + island.width) - 1
        );

        const int minY = std::max(0, static_cast<int>(island.y));
        const int maxY = std::min(
            screenHeight - 1,
            static_cast<int>(island.y + island.height) - 1
        );

        for (int y = minY; y <= maxY; ++y)
        {
            for (int x = minX; x <= maxX; ++x)
            {
                islandMask[y * screenWidth + x] = 1;
            }
        }
    }
}

// Calcula una altura (Y de la superficie) para cada columna de píxeles.
void Map::generateHeightmap()
{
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

void Map::draw() const
{
    if (terrainTexture.id != 0)
    {
        DrawTexture(terrainTexture, 0, 0, WHITE);
    }

    // Sin capa preparada (p. ej. no se llamó a updateWaterLayer) se dibuja directo.
    if (waterLayer.id != 0)
    {
        drawWaterLayer(255);
    }
    else
    {
        drawWater();
    }

    drawIslands();

    for (const SpawnBase& base : spawnBases)
    {
        base.draw();
    }
}

void Map::updateWaterLayer()
{
    if (waterLayer.id == 0)
    {
        waterLayer = LoadRenderTexture(screenWidth, screenHeight);
    }

    BeginTextureMode(waterLayer);
    ClearBackground(BLANK);

    // El color se mezcla como siempre, pero el alpha se acumula
    // (ONE, 1-src): así el oscurecimiento no vuelve transparente el agua
    // de la capa. El resultado queda con alpha premultiplicado.
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA,
                              RL_ONE, RL_ONE_MINUS_SRC_ALPHA,
                              RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
    drawWater();
    EndBlendMode();

    EndTextureMode();
}

void Map::drawWaterOverlay() const
{
    if (waterLayer.id != 0)
    {
        drawWaterLayer(WATER_OVERLAY_ALPHA);
    }
}

// Pinta la capa del agua con la opacidad dada (255 = opaca).
void Map::drawWaterLayer(unsigned char alpha) const
{
    // La capa tiene alpha premultiplicado: el tinte escala también el color.
    const Color tint = {alpha, alpha, alpha, alpha};

    // Las RenderTexture de OpenGL están invertidas en vertical.
    const Rectangle src = {
        0, 0,
        static_cast<float>(waterLayer.texture.width),
        -static_cast<float>(waterLayer.texture.height)
    };

    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawTextureRec(waterLayer.texture, src, {0, 0}, tint);
    EndBlendMode();
}

void Map::drawWater() const
{
    const int waterTop = getWaterTopY();
    const int waterHeight = screenHeight - waterTop;

    if (waterHeight <= 0)
    {
        return;
    }

    ResourceManager& resources = ResourceManager::Get();
    const Texture2D surface = resources.GetTexture(WATER_SURFACE_SPRITE);
    const Texture2D body = resources.GetTexture(WATER_BODY_SPRITE);

    // Respaldo: si falta alguna textura, el agua se dibuja con color plano.
    if (surface.id == 0 || body.id == 0)
    {
        DrawRectangle(0, waterTop, screenWidth, waterHeight, BLUE);
        return;
    }

    const float time = static_cast<float>(GetTime());
    const float bottom = static_cast<float>(screenHeight);

    // La superficie se sube para que su primera fila opaca quede en waterTop:
    // las crestas sobresalen un poco y por debajo del nivel no queda hueco.
    const float surfaceTop = waterTop - WATER_SURFACE_OPAQUE_ROW * WATER_SCALE;
    const float surfaceHeight = WATER_SURFACE_SRC_HEIGHT * WATER_SCALE;
    const float bodyTop = surfaceTop + surfaceHeight;

    // Cuerpo: bandas apiladas hasta el borde inferior, cada una con su
    // desfase y su velocidad (más lenta cuanto más profunda).
    const float bodyTileW = body.width * WATER_SCALE;
    const float bandH = WATER_BAND_SRC_HEIGHT * WATER_SCALE;

    int band = 0;
    float speed = WATER_BODY_SPEED;
    for (float y = bodyTop; y < bottom; y += bandH, ++band, speed *= WATER_BAND_SLOWDOWN)
    {
        const float phase = std::fmod(band * WATER_BAND_PHASE_STEP, 1.0f) * bodyTileW;
        const float offset = std::fmod(phase + time * speed, bodyTileW);

        // La última banda se recorta en el borde de la pantalla.
        const float rowH = std::min(bandH, bottom - y);
        const float srcY = WATER_BAND_FIRST_ROW + (band % WATER_BAND_COUNT) * WATER_BAND_SRC_HEIGHT;
        const Rectangle src{0, srcY, float(body.width), rowH / WATER_SCALE};

        for (float x = -offset; x < screenWidth; x += bodyTileW)
        {
            DrawTexturePro(body, src, {x, y, bodyTileW, rowH}, {0, 0}, 0, WHITE);
        }
    }

    drawWaterDepthShade(bodyTop);

    // Superficie: solo la mitad superior del sprite, cuyo degradado acaba
    // en el mismo azul con el que empieza el cuerpo (unión sin costura).
    const float surfaceTileW = surface.width * WATER_SCALE;
    const float surfaceOffset = std::fmod(time * WATER_SURFACE_SPEED, surfaceTileW);
    const float surfaceH = std::min(surfaceHeight, bottom - surfaceTop);
    const Rectangle src{0, 0, float(surface.width), surfaceH / WATER_SCALE};

    for (float x = -surfaceOffset; x < screenWidth; x += surfaceTileW)
    {
        DrawTexturePro(surface, src, {x, surfaceTop, surfaceTileW, surfaceH}, {0, 0}, 0, WHITE);
    }
}

// Oscurece el cuerpo del agua cuanto más profundo, desde shadeTop hacia abajo.
void Map::drawWaterDepthShade(float shadeTop) const
{
    const float bottom = static_cast<float>(screenHeight);
    if (shadeTop >= bottom)
    {
        return;
    }

    const float fullDepth = screenHeight * WATER_DEPTH_FULL;
    const float gradientEnd = std::min(bottom, shadeTop + fullDepth);

    // Alpha que se alcanza donde acaba el degradado (menor si el agua es poco profunda).
    const float endAlpha = WATER_DEPTH_MAX_ALPHA * (gradientEnd - shadeTop) / fullDepth;

    Color top = WATER_DEPTH_COLOR;
    top.a = 0;
    Color end = WATER_DEPTH_COLOR;
    end.a = static_cast<unsigned char>(endAlpha);

    const int y0 = static_cast<int>(shadeTop);
    const int y1 = static_cast<int>(std::ceil(gradientEnd));
    DrawRectangleGradientV(0, y0, screenWidth, y1 - y0, top, end);

    // Por debajo del degradado, oscuridad máxima uniforme.
    if (y1 < screenHeight)
    {
        DrawRectangle(0, y1, screenWidth, screenHeight - y1, end);
    }
}

// Dibuja todas las islas de golpe con la textura generada.
void Map::drawIslands() const
{
    DrawTexture(islandTexture, 0, 0, WHITE);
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

    // Buscamos el primer píxel sólido, sea terreno o isla.
    for (int y = startY; y < screenHeight; ++y)
    {
        if (isSolid(pixelX, y) || isIslandSolid(pixelX, y))
        {
            return y;
        }
    }

    return screenHeight;
}

int Map::getWaterTopY() const
{
    const int waterHeight = std::max(
        1,
        screenHeight * config.waterHeightPercent / 100
    );

    return std::max(0, screenHeight - waterHeight - static_cast<int>(waterRise));
}

float Map::waterRiseForRound(int round, int startRound) const
{
    return screenHeight * config.waterRisePercent / 100.0f * std::max(0, round - startRound + 1);
}

void Map::raiseWater(float pixels)
{
    waterRise = std::min(static_cast<float>(screenHeight), waterRise + std::max(0.0f, pixels));
}

bool Map::checkCollision(Rectangle entity) const
{
    if (terrainMask.empty() && islandMask.empty())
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
            if (isSolid(x, y) || isIslandSolid(x, y))
            {
                return true;
            }
        }
    }

    return false;
}

bool Map::checkCollisionProjectile(Vector2 center, float radius) const
{
    if ((terrainMask.empty() && islandMask.empty()) || radius <= 0.0f)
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
            if (!isSolid(x, y) && !isIslandSolid(x, y))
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

    return false;
}

Vector2 Map::getCollisionNormal(Vector2 center, float radius) const
{
    if ((terrainMask.empty() && islandMask.empty()) || radius <= 0.0f)
    {
        return { 0.0f, -1.0f };
    }

    const int minX = std::max(0, static_cast<int>(std::floor(center.x - radius)));
    const int maxX = std::min(screenWidth - 1, static_cast<int>(std::ceil(center.x + radius)));
    const int minY = std::max(0, static_cast<int>(std::floor(center.y - radius)));
    const int maxY = std::min(screenHeight - 1, static_cast<int>(std::ceil(center.y + radius)));

    // Suma las direcciones que van de cada píxel sólido al centro.
    Vector2 normal = { 0.0f, 0.0f };

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            if (!isSolid(x, y) && !isIslandSolid(x, y)) continue;

            const float dx = center.x - static_cast<float>(x);
            const float dy = center.y - static_cast<float>(y);
            const float distance = std::sqrt(dx * dx + dy * dy);

            if (distance <= 0.0001f || distance > radius) continue;

            normal.x += dx / distance;
            normal.y += dy / distance;
        }
    }

    const float length = std::sqrt(normal.x * normal.x + normal.y * normal.y);
    if (length <= 0.0001f) return { 0.0f, -1.0f };

    return { normal.x / length, normal.y / length };
}

// Borra todos los píxeles sólidos dentro del círculo de la explosión.
bool Map::destroyTerrainAt(Vector2 impactPoint, float radius)
{
    if (radius <= 0.0f || (terrainMask.empty() && islandMask.empty()))
    {
        return false;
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

    Color* terrainPixels = nullptr;
    Color* islandPixels = nullptr;

    if (terrainImage.data != nullptr)
    {
        terrainPixels = static_cast<Color*>(terrainImage.data);
    }

    if (islandImage.data != nullptr)
    {
        islandPixels = static_cast<Color*>(islandImage.data);
    }

    bool terrainChanged = false;
    bool islandChanged = false;

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            const float dx = x - impactPoint.x;
            const float dy = y - impactPoint.y;

            if (dx * dx + dy * dy <= radiusSquared)
            {
                const int index = y * screenWidth + x;

                if (!terrainMask.empty() && terrainMask[index] != 0)
                {
                    terrainMask[index] = 0;
                    terrainChanged = true;

                    if (terrainPixels != nullptr)
                    {
                        terrainPixels[index] = BLANK;
                    }
                }

                if (!islandMask.empty() && islandMask[index] != 0)
                {
                    islandMask[index] = 0;
                    islandChanged = true;

                    if (islandPixels != nullptr)
                    {
                        islandPixels[index] = BLANK;
                    }
                }
            }
        }
    }

    // Actualizamos solo la textura que ha cambiado.
    if (terrainChanged && terrainTexture.id != 0 && terrainPixels != nullptr)
    {
        UpdateTexture(terrainTexture, terrainImage.data);
    }

    if (islandChanged && islandTexture.id != 0 && islandPixels != nullptr)
    {
        UpdateTexture(islandTexture, islandImage.data);
    }

    return terrainChanged || islandChanged;
}

const std::vector<SpawnBase>& Map::getSpawnBases() const
{
    return spawnBases;
}

bool Map::isSolid(int x, int y) const
{
    return IsMaskSolid(terrainMask, screenWidth, screenHeight, x, y);
}

bool Map::isIslandSolid(int x, int y) const
{
    return IsMaskSolid(islandMask, screenWidth, screenHeight, x, y);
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

// Pinta las islas con las mismas texturas que el terreno:
// hierba arriba y relleno de tierra debajo.
void Map::updateIslandTexture()
{
    if (islandTexture.id != 0)
    {
        UnloadTexture(islandTexture);
        islandTexture = {};
    }

    if (islandImage.data != nullptr)
    {
        UnloadImage(islandImage);
        islandImage = {};
    }

    if (groundGrassImage.data == nullptr && groundFillImage.data == nullptr)
    {
        return;
    }

    if (islandMask.empty())
    {
        return;
    }

    // Imagen transparente del tamaño de la pantalla.
    islandImage = GenImageColor(screenWidth, screenHeight, BLANK);

    Color* pixels = static_cast<Color*>(islandImage.data);

    // 1. Pintamos de tierra todas las islas que siguen siendo sólidas.
    for (int y = 0; y < screenHeight; ++y)
    {
        for (int x = 0; x < screenWidth; ++x)
        {
            const int index = y * screenWidth + x;

            if (islandMask[index] == 0)
            {
                continue;
            }

            pixels[index] = sampleFillColor(x, y);
        }
    }

    // 2. Reborde oscuro en el borde de la tierra.
    const Color borderColor = { 45, 28, 16, 255 };
    const int borderThickness = 2;

    for (int y = 0; y < screenHeight; ++y)
    {
        for (int x = 0; x < screenWidth; ++x)
        {
            const int index = y * screenWidth + x;

            if (islandMask[index] == 0)
            {
                continue;
            }

            bool edge = false;

            // Solo izquierda, derecha y abajo: nunca encima.
            for (int dist = 1; dist <= borderThickness; ++dist)
            {
                if (!isIslandSolid(x - dist, y) ||
                    !isIslandSolid(x + dist, y) ||
                    !isIslandSolid(x, y + dist))
                {
                    edge = true;
                }
            }

            if (edge)
            {
                pixels[index] = borderColor;
            }
        }
    }

    // 3. Hierba encima, solo en las islas con superficie.
    int grassDepth = config.islandGrassDepth;

    if (grassDepth < 1)
    {
        grassDepth = 1;
    }

    for (int i = 0; i < static_cast<int>(islands.size()); ++i)
    {
        const bool hasGrassTop = (i == 0 || i >= megaLayerCount);

        if (!hasGrassTop)
        {
            continue;
        }

        const Rectangle& island = islands[i];

        const int minX = std::max(0, static_cast<int>(island.x));
        const int maxX = std::min(
            screenWidth - 1,
            static_cast<int>(island.x + island.width) - 1
        );

        for (int depth = 0; depth < grassDepth; ++depth)
        {
            const int y = static_cast<int>(island.y) + depth;

            if (y < 0 || y >= screenHeight)
            {
                continue;
            }

            for (int x = minX; x <= maxX; ++x)
            {
                const int index = y * screenWidth + x;

                if (islandMask[index] == 0)
                {
                    continue;
                }

                pixels[index] = sampleGrassColor(x, depth, grassDepth);
            }
        }
    }

    islandTexture = LoadTextureFromImage(islandImage);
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

// Devuelve un color de la franja de hierba para una profundidad dada.
Color Map::sampleGrassColor(int x, int depth, int grassDepth) const
{
    if (groundGrassImage.data == nullptr || grassDepth < 1)
    {
        return GREEN;
    }

    // La parte superior del asset es transparente; usamos su banda sólida.
    const int grassTop = groundGrassImage.height * 22 / 100;
    const int usableHeight = groundGrassImage.height - grassTop;

    const int sx = x % groundGrassImage.width;
    const int sy = grassTop + depth * usableHeight / grassDepth;

    Color color = GetImageColor(groundGrassImage, sx, sy);
    color.a = 255;
    return color;
}

// Devuelve un color de la textura de tierra para un píxel.
Color Map::sampleFillColor(int x, int y) const
{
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

    int grassDepth = config.groundGrassDepth;

    if (grassDepth < 1)
    {
        grassDepth = 1;
    }

    for (int y = 0; y < screenHeight; ++y)
    {
        for (int x = 0; x < screenWidth; ++x)
        {
            if (!isSolid(x, y))
            {
                continue;
            }

            const int index = y * screenWidth + x;
            const int depth = y - surface[x];

            if (depth < grassDepth)
            {
                pixels[index] = sampleGrassColor(x, depth, grassDepth);
            }
            else
            {
                pixels[index] = sampleFillColor(x, y);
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

    islandMask.clear();

    if (islandTexture.id != 0)
    {
        UnloadTexture(islandTexture);
        islandTexture = {};
    }

    if (islandImage.data != nullptr)
    {
        UnloadImage(islandImage);
        islandImage = {};
    }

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

    if (waterLayer.id != 0)
    {
        UnloadRenderTexture(waterLayer);
        waterLayer = {};
    }
}

Map::~Map()
{
    unloadTerrain();
}