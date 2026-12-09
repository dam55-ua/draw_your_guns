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
      traveledDistance(0.0f),
      fuseTime(0.0f),
      fuseTimer(0.0f)
{
}

void Projectile::Configure(const char* texture, float newRadius, float newWidth,
                           float newMaxRange, float newFuseTime)
{
    texturePath = texture;
    radius = newRadius;
    renderWidth = newWidth;
    maxRange = newMaxRange;
    fuseTime = newFuseTime;
}

void Projectile::SetExplosion(float radius, int damage, bool large)
{
    explosionRadius = radius;
    explosionDamage = damage;
    largeExplosion = large;
}

void Projectile::SetOwnerTeam(int team)
{
    ownerTeam = team;
}

void Projectile::Launch(const ShotData& shot)
{
    position = shot.origin;
    previousPosition = shot.origin;
    velocity = shot.velocity;
    gravity = shot.gravity;
    traveledDistance = 0.0f;
    fuseTimer = 0.0f;
    resting = false;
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
    fuseTimer = 0.0f;
    resting = false;
    active = true;
}

void Projectile::Update(float deltaTime)
{
    if (!active) {
        return;
    }

    fuseTimer += deltaTime;

    // Parada en el suelo: solo corre la mecha.
    if (resting) {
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

void Projectile::Stop(Vector2 point)
{
    position = point;
    previousPosition = point;
    velocity = { 0.0f, 0.0f };
    gravity = 0.0f;
    resting = true;
}

void Projectile::Bounce(Vector2 impactPoint, Vector2 normal,
                        float bounce, float friction, float stopSpeed)
{
    // Apoya el proyectil en la superficie.
    position = { impactPoint.x + normal.x * 0.5f, impactPoint.y + normal.y * 0.5f };
    previousPosition = position;

    // Rebota solo la velocidad que entra en la superficie.
    const float normalSpeed = velocity.x * normal.x + velocity.y * normal.y;
    if (normalSpeed < 0.0f)
    {
        velocity.x -= (1.0f + bounce) * normalSpeed * normal.x;
        velocity.y -= (1.0f + bounce) * normalSpeed * normal.y;
    }

    // Frena el resto.
    velocity.x *= friction;
    velocity.y *= friction;

    // Si va muy lento, se queda quieta en el sitio.
    if (velocity.x * velocity.x + velocity.y * velocity.y < stopSpeed * stopSpeed)
    {
        velocity = { 0.0f, 0.0f };
        gravity = 0.0f;
        resting = true;
    }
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

Vector2 Projectile::GetVelocity() const
{
    return velocity;
}

bool Projectile::HasFuse() const
{
    return fuseTime > 0.0f;
}

bool Projectile::IsResting() const
{
    return resting;
}

float Projectile::GetFuseTime() const
{
    return fuseTime;
}

float Projectile::GetFuseTimer() const
{
    return fuseTimer;
}

float Projectile::GetExplosionRadius() const
{
    return explosionRadius;
}

int Projectile::GetExplosionDamage() const
{
    return explosionDamage;
}

bool Projectile::IsLargeExplosion() const
{
    return largeExplosion;
}

int Projectile::GetOwnerTeam() const
{
    return ownerTeam;
}
