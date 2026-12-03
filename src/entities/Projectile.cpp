#include "Projectile.hpp"
#include <ResourceManager.hpp>

#include <cmath>

Projectile::Projectile()
    : position{0.0f, 0.0f},
      velocity{0.0f, 0.0f},
      previousPosition{0.0f, 0.0f},
      radius(8.0f),
      gravity(GameConfig::GRAVITY),
      active(false)
{
}

void Projectile::Launch(const ShotData& shot)
{
    position = shot.origin;
    previousPosition = shot.origin;
    velocity = shot.velocity;
    gravity = shot.gravity;
    active = true;
}

void Projectile::Launch(Vector2 origin, float angle, float power)
{
    position = origin;

    previousPosition = origin;

    float angleRadians = angle * DEG2RAD;

    velocity.x = std::cos(angleRadians) * power;
    velocity.y = -std::sin(angleRadians) * power;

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
}

void Projectile::Render() const
{
    if (!active) {
        return;
    }

    const Texture2D texture = ResourceManager::Get().GetTexture("assets/sprites/projectiles/misil.png");

    if (texture.id == 0) {
        DrawCircleV(position, radius, RED);
        return;
    }

    const float width = radius * 3.0f;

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

Vector2 Projectile::GetPreviousPosition() const
{
    return previousPosition;
}