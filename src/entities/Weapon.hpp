#pragma once
#include <raylib.h>
#include <Inventory.hpp>

// Valores de un arma: visual del personaje, proyectil y explosión.
struct WeaponStats
{
    // Aspecto del arma en la mano.
    const char* weaponTexture;
    float weaponWidth;
    float textureWidthPx;   // ancho original del PNG, para calcular el muzzle
    Vector2 gripPx;
    Vector2 muzzlePx;

    // Sonido al disparar
    const char* shotSound;

    // Disparo: si fixedSpeed es 0, se usa speedScale * potencia.
    float speedScale;
    float fixedSpeed;
    float gravityScale;
    int pellets;       // 1 = un solo proyectil
    float spreadDeg;   // dispersión total en grados

    // Proyectil.
    const char* projectileTexture;
    float projectileRadius;
    float projectileWidth;
    float maxRange;   // 0 = sin límite
    float fuseTime;   // 0 = explota al impactar; >0 = mecha en segundos

    // Explosión.
    float explosionRadius;
    int maxDamage;
    bool largeExplosion;

    // Coste base de los niveles de potencia (issue #94): nivel × coste base.
    int powerLevelBaseCost;
};

// Arma construida a partir del objeto elegido en el inventario.
class Weapon
{
    public:
        explicit Weapon(Item item);

        const WeaponStats& GetStats() const;

    private:
        WeaponStats stats{};
};
