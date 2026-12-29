#include "Weapon.hpp"
#include <GameTypes.hpp>

Weapon::Weapon(Item item)
{
    if (item == Item::Bazooka)
    {
        // Bazooka: potencia variable, gravedad normal y explosión grande.
        stats.weaponTexture = "assets/sprites/weapons/bazoca.png";
        stats.weaponWidth = 42.0f;
        stats.textureWidthPx = 768.0f;
        stats.gripPx = { 420.0f, 270.0f };
        stats.muzzlePx = { 715.0f, 175.0f };
        stats.shotSound = "weapons/bazooka_launch.wav";

        stats.speedScale = GameConfig::SHOT_SPEED_SCALE;
        stats.fixedSpeed = 0.0f;
        stats.gravityScale = 1.0f;
        stats.pellets = 1;
        stats.spreadDeg = 0.0f;

        stats.projectileTexture = "assets/sprites/projectiles/misil.png";
        stats.projectileRadius = GameConfig::BAZOOKA_PROJECTILE_RADIUS;
        stats.projectileWidth = GameConfig::BAZOOKA_PROJECTILE_WIDTH;
        stats.maxRange = 0.0f;   // sin límite de distancia
        stats.fuseTime = 0.0f;   // explota al impactar

        stats.explosionRadius = 50.0f;
        stats.maxDamage = static_cast<int>(GameConfig::EXPLOSION_MAX_DAMAGE);
        stats.largeExplosion = true;
        stats.powerLevelBaseCost = GameConfig::POWER_COST_BAZOOKA;
        return;
    }

    if (item == Item::Sniper)
    {
        // Francotirador: bala recta, muy rápida, rango infinito y daño alto.
        stats.weaponTexture = "assets/sprites/weapons/francotirador_derecha.png";
        stats.weaponWidth = 56.0f;
        stats.textureWidthPx = 800.0f;
        stats.gripPx = { 300.0f, 200.0f };
        stats.muzzlePx = { 740.0f, 150.0f };
        stats.shotSound = "weapons/sniper_shot.wav";

        stats.speedScale = 0.0f;
        stats.fixedSpeed = 4000.0f;
        stats.gravityScale = 0.0f;
        stats.pellets = 1;
        stats.spreadDeg = 0.0f;

        stats.projectileTexture = "assets/sprites/projectiles/bala.png";
        stats.projectileRadius = 4.0f;
        stats.projectileWidth = 24.0f;
        stats.maxRange = 0.0f;   // sin límite
        stats.fuseTime = 0.0f;   // explota al impactar

        stats.explosionRadius = 20.0f;
        stats.maxDamage = 50;
        stats.largeExplosion = false;
        stats.powerLevelBaseCost = GameConfig::POWER_COST_SNIPER;
        return;
    }

    if (item == Item::Shotgun)
    {
        // Escopeta: 8 perdigones pequeños que se abren en abanico.
        stats.weaponTexture = "assets/sprites/weapons/escopeta.png";
        stats.weaponWidth = 56.0f;
        stats.textureWidthPx = 800.0f;
        stats.gripPx = { 300.0f, 280.0f };
        stats.muzzlePx = { 750.0f, 180.0f };
        stats.shotSound = "weapons/shotgun_shot.wav";

        stats.speedScale = 0.0f;
        stats.fixedSpeed = 1800.0f;
        stats.gravityScale = 0.0f;
        stats.pellets = 8;
        stats.spreadDeg = 24.0f;

        stats.projectileTexture = "assets/sprites/projectiles/bala_escopeta.png";
        stats.projectileRadius = 3.0f;
        stats.projectileWidth = 10.0f;
        stats.maxRange = 450.0f;
        stats.fuseTime = 0.0f;   // explota al impactar

        stats.explosionRadius = 8.0f;
        stats.maxDamage = 10;
        stats.largeExplosion = false;
        stats.powerLevelBaseCost = GameConfig::POWER_COST_SHOTGUN;
        return;
    }

    if (item == Item::Grenade)
    {
        // Granada: mismo lanzamiento parabólico que la bazooka, pero en vez
        // de explotar al impactar espera 3 segundos de mecha.
        stats.weaponTexture = "assets/sprites/weapons/granada.png";
        stats.weaponWidth = 18.0f;
        stats.textureWidthPx = 544.0f;
        stats.gripPx = { 272.0f, 480.0f };
        stats.muzzlePx = { 272.0f, 480.0f };   // sale de la mano
        stats.shotSound = "weapons/grenade_throw.wav";

        stats.speedScale = GameConfig::SHOT_SPEED_SCALE;
        stats.fixedSpeed = 0.0f;
        stats.gravityScale = 1.0f;
        stats.pellets = 1;
        stats.spreadDeg = 0.0f;

        stats.projectileTexture = "assets/sprites/projectiles/granada_lanzada.png";
        stats.projectileRadius = GameConfig::GRENADE_PROJECTILE_RADIUS;
        stats.projectileWidth = GameConfig::GRENADE_PROJECTILE_WIDTH;
        stats.maxRange = 0.0f;
        stats.fuseTime = GameConfig::GRENADE_FUSE_SECONDS;

        stats.explosionRadius = GameConfig::GRENADE_EXPLOSION_RADIUS;
        stats.maxDamage = static_cast<int>(GameConfig::EXPLOSION_MAX_DAMAGE);
        stats.largeExplosion = true;
        stats.powerLevelBaseCost = GameConfig::POWER_COST_GRENADE;
        return;
    }

    // Pistola por defecto (arma inicial). También sirve de fallback para
    // objetos que todavía no tienen arma implementada (jetpack).
    stats.weaponTexture = "assets/sprites/weapons/pistola.png";
    stats.weaponWidth = 34.0f;
    stats.textureWidthPx = 768.0f;
    stats.gripPx = { 220.0f, 420.0f };
    stats.muzzlePx = { 710.0f, 210.0f };
    stats.shotSound = "weapons/pistol_shot.wav";

    stats.speedScale = 0.0f;
    stats.fixedSpeed = GameConfig::PISTOL_FIXED_SPEED;
    stats.gravityScale = GameConfig::PISTOL_GRAVITY_SCALE;
    stats.pellets = 1;
    stats.spreadDeg = 0.0f;

    stats.projectileTexture = "assets/sprites/projectiles/bala.png";
    stats.projectileRadius = GameConfig::PISTOL_PROJECTILE_RADIUS;
    stats.projectileWidth = GameConfig::PISTOL_PROJECTILE_WIDTH;
    stats.maxRange = 700.0f;
    stats.fuseTime = 0.0f;   // explota al impactar

    stats.explosionRadius = GameConfig::PISTOL_EXPLOSION_RADIUS;
    stats.maxDamage = static_cast<int>(GameConfig::PISTOL_MAX_DAMAGE);
    stats.largeExplosion = false;
    stats.powerLevelBaseCost = GameConfig::POWER_COST_PISTOL;
}

const WeaponStats& Weapon::GetStats() const
{
    return stats;
}
