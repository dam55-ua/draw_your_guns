#include "Explosion.hpp"
#include <ResourceManager.hpp>
#include <cmath>

Explosion::Explosion()
    : position{0.0f, 0.0f},
      radius(50.0f),
      duration(0.5f),
      elapsedTime(0.0f),
      active(false),
      large(false)

{
}

void Explosion::Activate(Vector2 impactPosition, bool largeExplosion, float explosionRadius)
{
    position = impactPosition;
    elapsedTime = 0.0f;
    active = true;
    large = largeExplosion;
    radius = explosionRadius;
}

void Explosion::Update(float deltaTime)
{
    if (!active) {
        return;
    }

    elapsedTime += deltaTime;

    if (elapsedTime >= duration) {
        active = false;
    }
}

void Explosion::Render() const
{
    if (!active) {
        return;
    }

    const char* path;

    if (large)
    {
        path = elapsedTime < duration * 0.5f
            ? "assets/sprites/effects/explosion_grande1.png"
            : "assets/sprites/effects/explosion_grande2.png";
    }
    else
    {
        path = elapsedTime < duration * 0.5f
            ? "assets/sprites/effects/explosion1.png"
            : "assets/sprites/effects/explosion2.png";
    }

    const Texture2D texture =
        ResourceManager::Get().GetTexture(path);

    if (texture.id == 0) {
        DrawCircleV(position, radius, Fade(ORANGE, 0.5f));
        return;
    }

    DrawTexturePro(
        texture,
        {
            0, 0,
            static_cast<float>(texture.width),
            static_cast<float>(texture.height)
        },
        {
            position.x,
            position.y,
            radius * 2,
            radius * 2
        },
        {radius, radius},
        0,
        WHITE
    );
}

bool Explosion::Contains(Vector2 point) const
{
    if (!active) {
        return false;
    }

    return CheckCollisionPointCircle(point, position, radius);
}

bool Explosion::IsActive() const
{
    return active;
}

float Explosion::GetRadius() const
{
    return radius;
}

int Explosion::CalculateDamage(
    Vector2 targetPosition,
    int maxDamage
) const
{
    if (!active || maxDamage <= 0) {
        return 0;
    }

    float dx = targetPosition.x - position.x;
    float dy = targetPosition.y - position.y;

    float distance = std::sqrt(dx * dx + dy * dy);

    if (distance >= radius) {
        return 0;
    }

    float damageFactor = 1.0f - distance / radius;

    return static_cast<int>(
        std::round(maxDamage * damageFactor)
    );
}