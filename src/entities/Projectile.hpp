#pragma once

#include "raylib.h"
#include "GameTypes.hpp"

class Projectile {
private:
    Vector2 position;
    Vector2 velocity;
    Vector2 previousPosition;

    float radius;
    float gravity;
    bool active;
    bool resting = false;   // parada en el suelo esperando la mecha
    const char* texturePath;
    float renderWidth;
    float maxRange;
    float traveledDistance;
    float fuseTime = 0.0f;   // 0 = explota al impactar
    float fuseTimer = 0.0f;  // tiempo transcurrido desde el lanzamiento

    // Explosión que deja este proyectil al impactar o al agotar la mecha.
    float explosionRadius = 0.0f;
    int explosionDamage = 0;
    bool largeExplosion = false;

    // Equipo que disparó (0 = izquierdo, 1 = derecho, -1 = ninguno).
    int ownerTeam = -1;

public:
    Projectile();

    // Cambia el aspecto, el radio de colisión, el alcance y la mecha del proyectil.
    // maxRange 0 = sin límite. fuseTime 0 = explota al impactar.
    void Configure(const char* texture, float newRadius, float newWidth,
                   float newMaxRange = 0.0f, float newFuseTime = 0.0f);
    // Guarda cómo debe explotar este proyectil (no depende del arma equipada después).
    void SetExplosion(float radius, int damage, bool large);
    // Guarda el equipo que dispara, para dar los créditos del impacto (issue #94).
    void SetOwnerTeam(int team);

    // Contrato con el turno del jugador: usa exactamente la fisica de GameTypes
    // (StepShot) para que la trayectoria previsualizada y la bala real coincidan.
    void Launch(const ShotData& shot);
    void Launch(Vector2 origin, float angle, float power);
    void Update(float deltaTime);
    void Render() const;
    void Deactivate();
    // Detiene el proyectil en un punto (granada en el agua) sin desactivarlo.
    void Stop(Vector2 point);
    // Al chocar: rebota un poco y frena según la normal de la superficie.
    void Bounce(Vector2 impactPoint, Vector2 normal, float bounce, float friction, float stopSpeed);

    float GetRadius() const;
    float GetMaxRange() const;
    float GetTraveledDistance() const;
    Vector2 GetPreviousPosition() const;
    Vector2 GetVelocity() const;
    bool HasFuse() const;
    bool IsResting() const;
    float GetFuseTime() const;
    float GetFuseTimer() const;
    float GetExplosionRadius() const;
    int GetExplosionDamage() const;
    bool IsLargeExplosion() const;
    int GetOwnerTeam() const;

    bool IsActive() const;
    Vector2 GetPosition() const;
};