#include "Map.hpp"
#include <ResourceManager.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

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

std::vector<int> Map::buildColumnEdges() const
{
    std::vector<int> columnEdges(config.terrainSegmentCount + 1);

    for (int i = 0; i <= config.terrainSegmentCount; ++i)
    {
        columnEdges[i] = i * screenWidth / config.terrainSegmentCount;
    }

    return columnEdges;
}

TerrainProfile Map::buildTerrainProfile() const
{
    TerrainProfile profile;

    // Bases de spawn
    for (const SpawnBase& base : spawnBases)
    {
        const Rectangle rect = base.getBase();
        profile.addFlatSection(rect.x, rect.x + rect.width, config.baseHeightPercent);
    }

    // Anclas aleatorias repartidas por el ancho, fuera de las bases.
    for (int i = 1; i < config.terrainAnchorCount - 1; ++i)
    {
        const float x = static_cast<float>(
            i * screenWidth / (config.terrainAnchorCount - 1)
        );

        if (!isInsideSpawnBase(x))
        {
            profile.addAnchor(
                x,
                GetRandomValue(config.minHeightPercent, config.maxHeightPercent)
            );
        }
    }

    profile.sortAnchors();
    return profile;
}

Segment Map::makeSegment(
    int leftX,
    int rightX,
    const TerrainProfile& profile) const
{
    const float sampleX = (leftX + rightX) * 0.5f;

    int heightPercent = profile.samplePercent(sampleX);

    if (!isInsideSpawnBase(sampleX))
    {
        heightPercent += GetRandomValue(-2, 2);
    }

    heightPercent = std::clamp(
        heightPercent,
        config.minHeightPercent,
        config.maxHeightPercent
    );

    const int width = rightX - leftX;
    const int height = screenHeight * heightPercent / 100;

    return Segment(
        width,
        height,
        BROWN,
        Rectangle{
            static_cast<float>(leftX),
            static_cast<float>(screenHeight - height),
            static_cast<float>(width),
            static_cast<float>(height)
        }
    );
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

void Map::generateSegments()
{
    segments.clear();
    screenWidth = GetScreenWidth();
    screenHeight = GetScreenHeight();

    const std::vector<int> columnEdges = buildColumnEdges();
    const TerrainProfile profile = buildTerrainProfile();

    segments.reserve(columnEdges.size() - 1);

    for (int i = 0; i + 1 < static_cast<int>(columnEdges.size()); ++i)
    {
        segments.push_back(
            makeSegment(columnEdges[i], columnEdges[i + 1], profile)
        );
    }
}

void Map::generateTerrain()
{
    generateSpawnBases();
    generateSegments();
    loadGroundImages();
    buildTerrainMask();
    updateTerrainTexture();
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

    for (int y = startY; y < screenHeight; ++y)
    {
        if (isSolid(pixelX, y))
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

    return false;
}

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

    const int updateMaxY = std::min(
        screenHeight - 1,
        maxY + config.groundTopDepth
    );

    updateTerrainTextureRegion(minX, minY, maxX, updateMaxY);
}

const std::vector<Segment>& Map::getSegments() const
{
    return segments;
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

void Map::buildTerrainMask()
{
    terrainMask.assign(screenWidth * screenHeight, 0);

    const int waterTopY = getWaterTopY();

    for (const Segment& segment : segments)
    {
        Rectangle bounds = segment.getBounds();

        const int startX = std::max(
            0,
            static_cast<int>(bounds.x)
        );

        const int endX = std::min(
            screenWidth,
            static_cast<int>(bounds.x + bounds.width)
        );

        const int startY = std::max(
            0,
            static_cast<int>(bounds.y)
        );

        for (int x = startX; x < endX; ++x)
        {
            for (int y = startY; y < waterTopY; ++y)
            {
                terrainMask[y * screenWidth + x] = 1;
            }
        }
    }
}

void Map::loadGroundImages()
{
    unloadGroundImages();

    Texture2D top = ResourceManager::Get().GetTexture(
        "assets/sprites/structures/ground_top.png"
    );

    if (top.id != 0)
    {
        groundTopImage = LoadImageFromTexture(top);
    }

    Texture2D fill = ResourceManager::Get().GetTexture(
        "assets/sprites/structures/ground_fill.png"
    );

    if (fill.id != 0)
    {
        groundFillImage = LoadImageFromTexture(fill);
    }
}

void Map::unloadGroundImages()
{
    if (groundTopImage.data != nullptr)
    {
        UnloadImage(groundTopImage);
        groundTopImage = {};
    }

    if (groundFillImage.data != nullptr)
    {
        UnloadImage(groundFillImage);
        groundFillImage = {};
    }
}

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

Color Map::sampleGroundColor(int x, int y, int surfaceY) const
{
    const int depth = y - surfaceY;
    const int topDepth = std::max(1, config.groundTopDepth);

    if (groundTopImage.data != nullptr && depth < topDepth)
    {
        const int sx = x % groundTopImage.width;
        const int sy = depth * groundTopImage.height / topDepth;

        Color color = GetImageColor(groundTopImage, sx, sy);

        // Si cae en una zona transparente entre matojos,
        // baja hasta encontrar el primer píxel opaco.
        if (color.a == 0)
        {
            for (int offset = 1; sy + offset < groundTopImage.height; ++offset)
            {
                Color next = GetImageColor(
                    groundTopImage,
                    sx,
                    sy + offset
                );

                if (next.a > 0)
                {
                    color = next;
                    break;
                }
            }
        }

        if (color.a > 0)
        {
            color.a = 255;
            return color;
        }
    }

    if (groundFillImage.data != nullptr)
    {
        const int sx = x % groundFillImage.width;
        const int sy = y % groundFillImage.height;

        Color color = GetImageColor(
            groundFillImage,
            sx,
            sy
        );

        if (color.a > 0)
        {
            color.a = 255;
            return color;
        }
    }

    return depth < topDepth ? GREEN : BROWN;
}

void Map::updateTerrainTexture()
{
    if (terrainImage.data != nullptr)
    {
        UnloadImage(terrainImage);
        terrainImage = {};
    }

    terrainImage = GenImageColor(screenWidth, screenHeight, BLANK);

    Color* pixels = static_cast<Color*>(terrainImage.data);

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

void Map::updateTerrainTextureRegion(
    int minX,
    int minY,
    int maxX,
    int maxY)
{
    if (terrainImage.data == nullptr ||
        terrainTexture.id == 0)
    {
        return;
    }

    minX = std::max(0, minX);
    minY = std::max(0, minY);

    maxX = std::min(screenWidth - 1, maxX);
    maxY = std::min(screenHeight - 1, maxY);

    if (minX > maxX || minY > maxY)
    {
        return;
    }

    const int width = maxX - minX + 1;
    const int height = maxY - minY + 1;

    std::vector<int> surface(width, screenHeight);

    for (int x = minX; x <= maxX; ++x)
    {
        surface[x - minX] = findSurfaceY(x, maxY);
    }

    std::vector<Color> regionPixels(width * height);

    Color* pixels = static_cast<Color*>(terrainImage.data);

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            Color color = BLANK;

            if (isSolid(x, y))
            {
                color = sampleGroundColor(
                    x,
                    y,
                    surface[x - minX]
                );
            }

            pixels[y * screenWidth + x] = color;
            regionPixels[(y - minY) * width + (x - minX)] = color;
        }
    }

    const Rectangle region = {
        static_cast<float>(minX),
        static_cast<float>(minY),
        static_cast<float>(width),
        static_cast<float>(height)
    };

    UpdateTextureRec(
        terrainTexture,
        region,
        regionPixels.data()
    );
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