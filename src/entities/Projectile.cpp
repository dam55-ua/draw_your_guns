#include "Projectile.hpp"
#include <ResourceManager.hpp>

#include <cmath>

Projectile::Projectile()
    : position{0.0f, 0.0f},
      velocity{0.0f, 0.0f},
      previousPosition{0.0f, 0.0f},
      radius(8.0f),
      gravity(GameConfig::GRAVITY),
      active(false),
      texturePath("assets/sprites/projectiles/misil.png"),
      renderWidth(24.0f),
      maxRange(0.0f),
      traveledDistance(0.0f)
{
}

void Projectile::Configure(const char* texture, float newRadius, float newWidth, float newMaxRange)
{
    texturePath = texture;
    radius = newRadius;
    renderWidth = newWidth;
    maxRange = newMaxRange;
}

void Projectile::Launch(const ShotData& shot)
{
    position = shot.origin;
    previousPosition = shot.origin;
    velocity = shot.velocity;
    gravity = shot.gravity;
    traveledDistance = 0.0f;
    active = true;
}

void Projectile::Launch(Vector2 origin, float angle, float power)
{
    position = origin;

    previousPosition = origin;

    float angleRadians = angle * DEG2RAD;

    velocity.x = std::cos(angleRadians) * power;
    velocity.y = -std::sin(angleRadians) * power;

    traveledDistance = 0.0f;
    active = true;
}

void Projectile::Update(float deltaTime)
{
    if (!active) {
        return;
    }

    velocity.y += gravity * deltaTime;
    previousPosition = position;
    position.x += velocity.x * deltaTime;
    position.y += velocity.y * deltaTime;

    // Distancia recorrida para saber cuándo se agota el alcance del arma.
    const float dx = position.x - previousPosition.x;
    const float dy = position.y - previousPosition.y;
    traveledDistance += std::sqrt(dx * dx + dy * dy);
}

void Projectile::Render() const
{
    if (!active) {
        return;
    }

    const Texture2D texture = ResourceManager::Get().GetTexture(texturePath);

    if (texture.id == 0) {
        DrawCircleV(position, radius, RED);
        return;
    }

    const float width = renderWidth;

    const float height = width * texture.height / texture.width;

    const float angle = std::atan2(velocity.y, velocity.x) * RAD2DEG;

    DrawTexturePro(
        texture,
        {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)},
        { position.x, position.y, width, height },
        {width / 2, height / 2},
        angle,
        WHITE
    );
}

bool Projectile::IsActive() const
{
    return active;
}

Vector2 Projectile::GetPosition() const
{
    return position;
}

void Projectile::Deactivate()
{
    active = false;
}

float Projectile::GetRadius() const
{
    return radius;
}

float Projectile::GetMaxRange() const
{
    return maxRange;
}

float Projectile::GetTraveledDistance() const
{
    return traveledDistance;
}

Vector2 Projectile::GetPreviousPosition() const
{
    return previousPosition;
}