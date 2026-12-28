#pragma once
#include <GameState.hpp>
#include <Player.hpp>
#include <Projectile.hpp>
#include <Explosion.hpp>
#include <Gravestone.hpp>
#include <Structure.hpp>
#include <StructureMenu.hpp>
#include <Inventory.hpp>
#include <vector>
#include <optional>
#include <array>
#include <RoundTracker.hpp>
#include <CreditWallet.hpp>
#include <MapEvent.hpp>
#include "map/Map.hpp"
#include <DeathSequence.hpp>

class MainGameState : public GameState
{
    public:
        explicit MainGameState(MapEventConfig config = {}, TeamAccessories accessories = {});
        ~MainGameState() override;

        void init() override;
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void unloadResources();
        float WaterRiseForRound(int round, int startRound) const;
        void RaiseWater(float pixels);
        Vector2 GetUfoTarget() const;
        bool AirstrikeHitsWater(Vector2 position) const;
        bool AirstrikeHits(Vector2 position) const;
        void ApplyEventBlast(Vector2 center, float radius, float damage);


        void RequestAbandon();
        void RequestRestart();

        void pause() override {};
        void resume() override;

    private:
        float GetGroundY() const;
        void NextTurn();
        void BeginTurn(bool newRound);
        void SetJetpackAudio(bool active);
        bool jetpackAudio = false;
        void ApplyImpact(Vector2 impactPosition, const Projectile& projectile);
        // Da créditos al equipo que disparó por la vida quitada a un enemigo.
        void RewardHit(int shooterTeam, int victimIndex, float hpLost);
        // Nivel de potencia (issue #94): la rueda del ratón lo sube o lo baja
        // y nunca deja elegir uno que el equipo no pueda pagar.
        void HandlePowerLevelInput(const Player& current);
        // Coste de un nivel de potencia con el arma indicada.
        static int GetPowerLevelCost(int level, Item item);
        void UpdateProjectiles(float deltaTime);
        // Daña las estructuras alcanzadas por una explosión y quita las destruidas.
        void DamageStructuresAt(Vector2 center, float radius);
        bool CheckGameOver();
        bool CheckPlayerImpact(Vector2 impactPosition, float radius) const;
        // Hitbox (jugador o lápida) que toca el proyectil, sin contar al tirador.
        std::optional<Rectangle> FindPlayerImpactBounds(Vector2 impactPosition, float radius) const;
        // Primer punto del tramo from->to en el que el proyectil toca una estructura.
        std::optional<Vector2> FindStructureImpact(Vector2 from, Vector2 to, float radius) const;
        void UpdateGravestones(float deltaTime);
        void DrownPlayersInWater();
        void ClampPlayerBounds(Player& player, float& minX, float& maxX) const;
        bool HasWallAhead(const Player& player, float direction, float deltaTime) const;
        // Suelo bajo unos pies (terreno o estructura) para un cuerpo de ancho 2*halfWidth.
        float GetGroundYAt(float x, float halfWidth, float feetY) const;
        void RenderHud() const;
        // Barra de combustible sobre el jugador actual si lleva el jetpack.
        void RenderJetpackFuelBar() const;
        void DrawBackground() const;
        // Menú de estructuras abierto o modo construcción activo: no se apunta ni se dispara.
        bool IsChoosingStructure() const { return structureMenu.IsOpen() || buildType.has_value(); }
        bool CanBuildThisTurn() const { return structuresPlacedThisTurn < GameConfig::STRUCTURES_PER_TURN; }
        Structure GetGhostStructure() const;
        bool CanPlaceStructure(const Structure& structure) const;

        void ProcessDeathEvent(DeathEvent event);

        std::vector<Player> players;
        std::vector<Gravestone> gravestones;
        std::vector<Structure> structures;   // estructuras colocadas por los jugadores
        StructureMenu structureMenu;
        std::optional<StructureType> buildType;   // tipo elegido en el menú (modo construcción)
        bool buildFlipped = false;                // espejo horizontal del fantasma (tecla R)
        int structuresPlacedThisTurn = 0;
        Inventory inventory;
        CreditWallet credits;   // créditos por equipo (issue #94)
        // Vida quitada a cada jugador por el disparo en curso. Se reinicia al
        // disparar, para que los perdigones de la escopeta no paguen de más.
        std::vector<float> shotDamageDealt;
        int powerLevel = 1;   // 1..POWER_LEVEL_MAX; vuelve a 1 al cambiar de turno
        std::vector<Projectile> projectiles;
        bool shotActive = false;
        Item shotItem = Item::Pistol;   // arma del disparo en curso
        int shotPowerLevel = 1;         // potencia del disparo en curso
        Explosion explosion;
        std::vector<Explosion> deathExplosions;
        DeathSequence deathSequence;
        bool eventDeaths = false;
        int currentPlayerIndex;
        int turnNumber = 1;   // Contador informativo del HUD.
        RoundTracker rounds;
        MapEventConfig eventConfig;
        TeamAccessories teamAccessories;
        MapEventManager events;
        std::optional<ShotData> pendingShot;
        // Cada tramo ocupa todo el espacio desde su superficie hasta el fondo de la ventana.
        Map map;  

        char entered_key;

        bool abandonRequested = false;
        bool restartRequested = false;
};
