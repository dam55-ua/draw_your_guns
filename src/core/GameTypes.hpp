#pragma once
#include <raylib.h>

namespace GameConfig
{
    // Fisica (unidades por segundo para poder usar delta time)
    const float GRAVITY = 1400.0f;
    const float SHOT_SPEED_SCALE = 4.0f;
    const float MOVE_SPEED = 220.0f;
    const float JUMP_SPEED = 580.0f;

    // Jetpack: aceleración hacia arriba mientras se mantiene la tecla (mayor
    // que la gravedad para poder despegar), velocidad máxima de subida y
    // combustible gastado por segundo (el depósito lleno es 100).
    const float JETPACK_THRUST = 2600.0f;
    const float JETPACK_MAX_RISE_SPEED = 320.0f;
    const float JETPACK_FUEL_PER_SECOND = 40.0f;

    // Turnos
    const float TURN_MOVE_BUDGET = 600.0f;

    // Jugador
    const float PLAYER_WIDTH = 22.0f;
    const float PLAYER_HEIGHT = 32.0f;
    const float PLAYER_MAX_HP = 100.0f;
    const float SCREEN_MARGIN = 10.0f;
    const float MAX_STEP_HEIGHT = 12.0f;
    const int MAX_PLAYERS_PER_TEAM = 2;

    // Lapida
    const float GRAVESTONE_WIDTH = 37.0f;
    const float GRAVESTONE_HEIGHT = 64.0f;

    // Estructuras colocables (issue #74)
    const float STRUCTURE_MAX_HP = 100.0f;
    const int   STRUCTURES_PER_TURN = 1;
    // Daño de una explosión que alcanza de lleno a una estructura (3 impactos la rompen).
    const float STRUCTURE_EXPLOSION_DAMAGE = 35.0f;
    // Margen que puede hundirse en el terreno para poder apoyarla en el suelo.
    const float STRUCTURE_TERRAIN_TOLERANCE = 6.0f;

    // Escenario
    const float GROUND_HEIGHT = 48.0f;

    //Duración Muerte de jugador
    const float DEATH_MESSAGE_DURATION = 2.0f;
    const float DEATH_EXPLOSION_WAIT = 0.7f;
    // Ahogamiento: el cuerpo se oscurece, se hunde y se desvanece en este tiempo.
    const float DROWN_DURATION = 1.0f;
    const float DROWN_SINK_DISTANCE = 14.0f;

    // Apuntado y trayectoria
    const float MAX_POWER = 700.0f;
    const float TRAJECTORY_STEP = 0.04f;
    const int   TRAJECTORY_POINTS = 40;
    const int   TRAJECTORY_DOT_RADIUS = 3;

    // Combate
    const float EXPLOSION_MAX_DAMAGE = 30.0f;

    // Créditos (issue #94). Son por equipo y se guardan en CreditWallet.
    const int CREDITS_START = 30;
    // Créditos por quitar a un enemigo una vida completa; un impacto parcial
    // paga en proporción al daño hecho.
    const int CREDITS_PER_HIT = 30;
    // Precio de una unidad de cada objeto limitado de la rueda.
    const int PRICE_BAZOOKA = 25;
    const int PRICE_GRENADE = 20;
    const int PRICE_JETPACK_REFILL = 15;
    // Combustible que añade una recarga comprada (el depósito lleno es 100).
    const float JETPACK_REFILL_AMOUNT = 50.0f;

    // Niveles de potencia del disparo: el nivel 1 es gratis y el resto
    // cuesta nivel × coste base del arma (las más potentes cuestan más).
    // Cada nivel por encima del 1 multiplica el radio de explosión y el daño
    // máximo por (1 + POWER_LEVEL_BONUS).
    const int   POWER_LEVEL_MAX = 3;
    const int   POWER_COST_PISTOL = 3;    // nivel 2: 6,  nivel 3: 9
    const int   POWER_COST_SHOTGUN = 5;   // nivel 2: 10, nivel 3: 15
    const int   POWER_COST_GRENADE = 6;   // nivel 2: 12, nivel 3: 18
    const int   POWER_COST_SNIPER = 8;    // nivel 2: 16, nivel 3: 24
    const int   POWER_COST_BAZOOKA = 10;   // nivel 2: 20, nivel 3: 30
    const float POWER_LEVEL_BONUS = 0.25f;

    // Pistola
    const float PISTOL_FIXED_SPEED = 2000.0f;
    const float PISTOL_GRAVITY_SCALE = 0.0f;
    const float PISTOL_PROJECTILE_RADIUS = 5.0f;
    const float PISTOL_PROJECTILE_WIDTH = 18.0f;
    const float PISTOL_EXPLOSION_RADIUS = 20.0f;
    const float PISTOL_MAX_DAMAGE = 15.0f;

    // Proyectiles
    const float BAZOOKA_PROJECTILE_RADIUS = 8.0f;
    const float BAZOOKA_PROJECTILE_WIDTH = 24.0f;

    // Granada: se lanza como la bazooka, pero explota tras la mecha.
    const float GRENADE_FUSE_SECONDS = 3.0f;
    const float GRENADE_PROJECTILE_RADIUS = 8.0f;
    const float GRENADE_PROJECTILE_WIDTH = 20.0f;
    const float GRENADE_EXPLOSION_RADIUS = 45.0f;
    const float GRENADE_BOUNCE = 0.4f;      // cuánto rebota al chocar
    const float GRENADE_FRICTION = 0.85f;   // frenado en cada choque
    const float GRENADE_STOP_SPEED = 40.0f; // por debajo, se detiene del todo
}

// Informacion completa de un disparo: es el contrato entre el turno actual
// (Player/MainGameState) y el sistema de proyectiles (feat/proyectile).
struct ShotData
{
    Vector2 origin   = { 0.0f, 0.0f };
    Vector2 velocity = { 0.0f, 0.0f };
    float   angleDeg = 0.0f;
    float   power    = 0.0f;
    float   gravity  = GameConfig::GRAVITY;

    bool IsValid() const { return power > 0.0f; }
};

// Integrador compartido: la trayectoria previsualizada y el proyectil real
// deben usar exactamente esta misma funcion.
inline Vector2 StepShot(const Vector2& position, Vector2& velocity, float dt, float gravity)
{
    velocity.y += gravity * dt;
    return { position.x + velocity.x * dt, position.y + velocity.y * dt };
}
