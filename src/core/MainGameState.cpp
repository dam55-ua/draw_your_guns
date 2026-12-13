#include <MainGameState.hpp>
#include <UfoEvent.hpp>
#include <WaterRiseEvent.hpp>
#include <AirstrikeEvent.hpp>
#include <GameOverState.hpp>
#include <PauseState.hpp>
#include <StateMachine.hpp>
#include <ResourceManager.hpp>
#include <Weapon.hpp>
#include <raylib.h>
#include <initializer_list>
#include <memory>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    // Normal y punto de contacto de un círculo que toca un rectángulo (hitbox de
    // un jugador o una lápida). Sirve para que la granada rebote contra él.
    struct RectContact
    {
        Vector2 point;   // punto de la superficie del rectángulo
        Vector2 normal;  // hacia fuera del rectángulo
    };

    RectContact GetRectContact(Vector2 center, const Rectangle& rect)
    {
        const float right = rect.x + rect.width;
        const float bottom = rect.y + rect.height;
        const Vector2 closest = { std::clamp(center.x, rect.x, right),
                                  std::clamp(center.y, rect.y, bottom) };
        const float dx = center.x - closest.x;
        const float dy = center.y - closest.y;
        const float length = std::sqrt(dx * dx + dy * dy);

        if (length > 0.0001f)
        {
            return { closest, { dx / length, dy / length } };
        }

        // El centro ya está dentro: sale por el lado más cercano.
        const float toLeft = center.x - rect.x;
        const float toRight = right - center.x;
        const float toTop = center.y - rect.y;
        const float toBottom = bottom - center.y;
        const float nearest = std::min({ toLeft, toRight, toTop, toBottom });

        if (nearest == toTop) return { { center.x, rect.y }, { 0.0f, -1.0f } };
        if (nearest == toLeft) return { { rect.x, center.y }, { -1.0f, 0.0f } };
        if (nearest == toRight) return { { right, center.y }, { 1.0f, 0.0f } };
        return { { center.x, bottom }, { 0.0f, 1.0f } };
    }
}

MainGameState::MainGameState(MapEventConfig config, TeamAccessories accessories): players{}, projectiles{}, shotActive(false), explosion(), currentPlayerIndex(0), eventConfig(config), teamAccessories(accessories), events(config), pendingShot(std::nullopt), 
								map(GetScreenWidth(), GetScreenHeight())
{
}
float MainGameState::GetGroundY() const
{
    return static_cast<float>(GetScreenHeight()) - GameConfig::GROUND_HEIGHT;
}

void MainGameState::init()
{

    // Precarga de recursos de combate.
    auto& resources = ResourceManager::Get();

    resources.GetTexture( "assets/sprites/effects/explosion1.png" );

    resources.GetTexture( "assets/sprites/effects/explosion2.png" );

    resources.GetTexture("assets/sprites/effects/explosion_grande1.png");
    
    resources.GetTexture("assets/sprites/effects/explosion_grande2.png");

    resources.GetTexture( "assets/sprites/projectiles/misil.png" );

    resources.GetTexture( "assets/sprites/projectiles/bala.png" );

    resources.GetTexture( "assets/sprites/projectiles/bala_escopeta.png" );

    resources.GetTexture( "assets/sprites/projectiles/granada_lanzada.png" );

    resources.GetTexture( "assets/sprites/weapons/granada.png" );

    resources.GetTexture( "assets/sprites/weapons/bazoca.png" );

    resources.GetTexture( "assets/sprites/weapons/francotirador_derecha.png" );

    resources.GetTexture( "assets/sprites/structures/lapida.png" );

    for (int i = 0; i < static_cast<int>(StructureType::Count); ++i)
        resources.GetTexture( Structure::GetTexturePath(static_cast<StructureType>(i)) );

    for (int i = static_cast<int>(Accessory::None) + 1; i < static_cast<int>(Accessory::Count); ++i)
        resources.GetTexture( GetAccessoryFile(static_cast<Accessory>(i)) );

    // Generamos el mapa
    map.generateTerrain();

    // Spawnean los jugadores
    const std::vector<SpawnBase>& bases = map.getSpawnBases();
    const Rectangle b0 = bases[0].getBase();
    const Rectangle b1 = bases[1].getBase();

    players.clear();
    deathExplosions.clear();
    deathSequence.Reset();

    for(int i = 0; i < GameConfig::MAX_PLAYERS_PER_TEAM; ++i){
        float t = (i + 0.5f) / GameConfig::MAX_PLAYERS_PER_TEAM;

        players.emplace_back(Player::Team::Left,  Vector2{ b0.x + b0.width * t, b0.y });
        players.back().SetAccessory(teamAccessories.left);
        players.emplace_back(Player::Team::Right, Vector2{ b1.x + b1.width * t, b1.y });
        players.back().SetAccessory(teamAccessories.right);
    }

    gravestones.clear();
    structures.clear();
    structureMenu.Close();
    buildType.reset();
    buildFlipped = false;
    structuresPlacedThisTurn = 0;

    // Inventario compartido: carga la rueda y reinicia los recursos de ambos equipos.
    inventory.Load();
    inventory.Reset();
    credits.Reset(GameConfig::CREDITS_START);
    shotDamageDealt.assign(players.size(), 0.0f);

    projectiles.clear();
    shotActive = false;
    explosion = Explosion();

    currentPlayerIndex = 0;
    rounds.Reset(static_cast<int>(players.size()));
    pendingShot = std::nullopt;
    players[currentPlayerIndex].ResetTurn();
    if (eventConfig.ufo) {
        resources.GetTexture("assets/sprites/events/ufo.png");
        events.Add(std::make_unique<UfoEvent>(eventConfig.ufoStartRound));
    }
    // El agua se dibuja reducida: el filtro bilineal evita bordes dentados.
    for (const char* water : {"assets/sprites/events/agua.png", "assets/sprites/events/agua_varias_olas.png"}) {
        Texture2D texture = resources.GetTexture(water);
        if (texture.id != 0) SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    if (eventConfig.water) events.Add(std::make_unique<WaterRiseEvent>(eventConfig.waterStartRound));
    if (eventConfig.airstrike) {
        ResourceManager::Get().GetTexture("assets/sprites/events/misil.png");
        events.Add(std::make_unique<AirstrikeEvent>(eventConfig.airstrikeStartRound, eventConfig.airstrikeInterval));
    }
    events.BeginRound(*this, rounds.GetRound());
}

void MainGameState::ClampPlayerBounds(Player& player, float& minX, float& maxX) const
{
    // Solo se limita a los bordes de la pantalla: los jugadores pueden acercarse al enemigo.
    (void)player;
    minX = GameConfig::SCREEN_MARGIN + GameConfig::PLAYER_WIDTH * 0.5f;
    maxX = static_cast<float>(GetScreenWidth()) - GameConfig::SCREEN_MARGIN - GameConfig::PLAYER_WIDTH * 0.5f;
}

void MainGameState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        // ESC primero cierra el inventario, el menú de estructuras o la construcción.
        if (inventory.IsOpen())
        {
            inventory.Close();
            return;
        }
        if (structureMenu.IsOpen())
        {
            structureMenu.Close();
            return;
        }
        if (buildType.has_value())
        {
            buildType.reset();
            return;
        }
        state_machine->add_state(std::make_unique<PauseState>(*this), false);
        return;
    }

    if (inventory.IsOpen())
    {
        inventory.Update(players[currentPlayerIndex], credits);
        return;
    }

    if (shotActive || events.IsActive() || deathSequence.IsActive()) return;

    Player& current = players[currentPlayerIndex];
    if (!current.IsAlive()) return;

    if ((IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_I)) &&
        !structureMenu.IsOpen() && !buildType.has_value())
    {
        current.ClearAim();
        inventory.Open(current);
        return;
    }

    if (IsKeyPressed(KEY_E))
    {
        if (structureMenu.IsOpen())
        {
            structureMenu.Close();
        }
        else if (CanBuildThisTurn())
        {
            buildType.reset();
            current.ClearAim();
            structureMenu.Open();
        }
        return;
    }

    if (structureMenu.IsOpen())
    {
        // Con el menú abierto el resto de controles del turno quedan bloqueados.
        if (const std::optional<StructureType> chosen = structureMenu.Update())
        {
            buildType = chosen;
        }
        return;
    }

    // Con el jetpack equipado W/UP impulsa (en update) en lugar de saltar.
    if ((IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) &&
        current.GetSelectedItem() != Item::Jetpack)
    {
        current.Jump();
    }

    if (buildType.has_value())
    {
        // Modo construcción: clic coloca, R voltea, clic derecho cancela. ENTER sigue pasando turno.
        if (IsKeyPressed(KEY_R)) buildFlipped = !buildFlipped;

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            const Structure ghost = GetGhostStructure();
            if (CanPlaceStructure(ghost))
            {
                structures.push_back(ghost);
                ++structuresPlacedThisTurn;
                buildType.reset();
            }
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) buildType.reset();
        else if (IsKeyPressed(KEY_ENTER)) NextTurn();
        return;
    }

    HandlePowerLevelInput(current);

    if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ||
     IsKeyPressed(KEY_SPACE)) && current.CanShoot())
    {
        const Item item = current.GetSelectedItem();
        const int team = static_cast<int>(current.GetTeam());

        // Sin munición: vuelve a la pistola.
        if (!ItemIsInfinite(item) && inventory.GetAmount(item, team) <= 0)
        {
            current.SetSelectedItem(Item::Pistol);
        }
        else
        {
            const Weapon weapon(item);
            const WeaponStats& stats = weapon.GetStats();

            // Cobra el nivel de potencia. Si el saldo ya no llega (p. ej. tras
            // comprar munición), baja al nivel más alto que se pueda pagar.
            while (powerLevel > 1 && !credits.TrySpend(team, GetPowerLevelCost(powerLevel, item)))
            {
                --powerLevel;
            }
            const float powerScale = 1.0f + GameConfig::POWER_LEVEL_BONUS
                                          * static_cast<float>(powerLevel - 1);
            const float explosionRadius = stats.explosionRadius * powerScale;
            const int maxDamage = static_cast<int>(
                std::lround(static_cast<float>(stats.maxDamage) * powerScale));

            // El arma elegida define los proyectiles que se lanzan.
            const ShotData base = current.BuildShot();
            pendingShot = base;

            projectiles.clear();
            shotActive = true;
            shotDamageDealt.assign(players.size(), 0.0f);

            const int pellets = stats.pellets > 0 ? stats.pellets : 1;
            for (int i = 0; i < pellets; ++i)
            {
                ShotData shot = base;

                // La escopeta abre los perdigones en abanico.
                if (pellets > 1)
                {
                    const float t = static_cast<float>(i) / static_cast<float>(pellets - 1);
                    const float offset = (t - 0.5f) * stats.spreadDeg;
                    const float rad = offset * DEG2RAD;
                    const float c = std::cos(rad);
                    const float s = std::sin(rad);

                    shot.velocity = {
                        base.velocity.x * c - base.velocity.y * s,
                        base.velocity.x * s + base.velocity.y * c
                    };
                    shot.angleDeg += offset;
                }

                Projectile pellet;
                pellet.Launch(shot);
                pellet.Configure(stats.projectileTexture,
                                 stats.projectileRadius,
                                 stats.projectileWidth,
                                 stats.maxRange,
                                 stats.fuseTime);
                pellet.SetExplosion(explosionRadius, maxDamage, stats.largeExplosion);
                pellet.SetOwnerTeam(team);
                projectiles.push_back(pellet);
            }

            // Gastar una unidad si el objeto es limitado.
            inventory.Consume(item, team);

            // Si era la última, se vuelve a la pistola.
            if (!ItemIsInfinite(item) && inventory.GetAmount(item, team) <= 0)
            {
                current.SetSelectedItem(Item::Pistol);
            }
        }
    }
    else if (IsKeyPressed(KEY_ENTER))
    {
        NextTurn();
    }
}

void MainGameState::update(float deltaTime)
{
    if (restartRequested)
    {
        state_machine->add_state(std::make_unique<MainGameState>(eventConfig, teamAccessories), true);
        return;
    }

    if (abandonRequested)
    {
        // Abandona el equipo del jugador actual: gana el rival.
        const Player::Team currentTeam = players[currentPlayerIndex].GetTeam();
        GameOverState::Result winner =  GameOverState::Result::LeftWins;
        if (currentTeam == Player::Team::Left)
            winner = GameOverState::Result::RightWins;

        state_machine->add_state(std::make_unique<GameOverState>(winner, eventConfig, teamAccessories), true);
        return;
    }

    if (inventory.IsOpen())
    {
        // La rueda es modal: congelamos el mundo mientras está abierta.
        return;
    }

    if (events.IsActive())
    {
        events.Update(*this, deltaTime);

        explosion.Update(deltaTime);

        for (Explosion& deathExplosion : deathExplosions)
        {
            deathExplosion.Update(deltaTime);
        }

        UpdateGravestones(deltaTime);
        return;
    }

    Player& current = players[currentPlayerIndex];

    if (!shotActive && !deathSequence.IsActive() && !structureMenu.IsOpen() &&
        !inventory.IsOpen())
    {
        float direction = 0.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  direction -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction += 1.0f;

        if (direction != 0.0f)
        {
            float minX = 0.0f;
            float maxX = 0.0f;
            ClampPlayerBounds(current, minX, maxX);

            if (!HasWallAhead(current, direction, deltaTime))
            {
                current.Move(direction, deltaTime, minX, maxX);
            }
        }

        // Jetpack: mientras se mantiene W/UP impulsa y gasta combustible.
        if (current.GetSelectedItem() == Item::Jetpack &&
            (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)))
        {
            const int team = static_cast<int>(current.GetTeam());
            if (inventory.GetJetpackFuel(team) > 0.0f)
            {
                inventory.ConsumeJetpackFuel(team, GameConfig::JETPACK_FUEL_PER_SECOND * deltaTime);
                current.Thrust();
            }

            // Depósito vacío: vuelve a la pistola, como con la munición.
            if (inventory.GetJetpackFuel(team) <= 0.0f)
            {
                current.SetSelectedItem(Item::Pistol);
            }
        }

        if (!buildType.has_value()) current.UpdateAim(GetMousePosition());
    }

    for (Player& player : players)
    {
        const Vector2 position = player.GetPosition();
        const float groundY = GetGroundYAt(position.x, GameConfig::PLAYER_WIDTH * 0.5f, position.y);

        player.Update(deltaTime, groundY);
    }

    // Quien cae al agua muere en el momento y se ahoga (sin explosión ni lápida).
    DrownPlayersInWater();

    if (!deathSequence.IsActive())
    {
        if (CheckGameOver()) return;

        if (!shotActive && players[currentPlayerIndex].GetHp() <= 0)
        {
            NextTurn();
        }
    }

    UpdateProjectiles(deltaTime);

    explosion.Update(deltaTime);

    for (Explosion& deathExplosion : deathExplosions)
    {
        deathExplosion.Update(deltaTime);
    }

    if (deathSequence.IsActive())
    {
        const bool explodeCurrent = deathSequence.Update(deltaTime);

        if (explodeCurrent)
        {
            ProcessDeathEvent(deathSequence.Current());
        }

        if (!deathSequence.IsActive())
        {
            if (!CheckGameOver())
            {
                if (!eventDeaths || !players[currentPlayerIndex].IsAlive()) NextTurn();
            }
            eventDeaths = false;
        }
    }

    UpdateGravestones(deltaTime);
}

float MainGameState::GetGroundYAt(float x, float halfWidth, float feetY) const
{
    float groundY = static_cast<float>(map.getGroundYAt(x, feetY));

    // Una estructura cuenta como suelo si su superficie no está más alta que un
    // escalón: así se sube por la escalera andando y se aterriza encima del suelo
    // al caer, pero se puede atravesar desde abajo al saltar.
    const float minX = x - halfWidth;
    const float maxX = x + halfWidth;
    const float stepLimit = feetY - GameConfig::MAX_STEP_HEIGHT;

    for (const Structure& structure : structures)
    {
        const Rectangle bounds = structure.GetBounds();
        if (maxX <= bounds.x || minX >= bounds.x + bounds.width) continue;

        const float top = structure.GetTopYOver(minX, maxX);
        if (top >= stepLimit && top < groundY) groundY = top;
    }

    return groundY;
}

bool MainGameState::HasWallAhead(const Player& player, float direction, float deltaTime) const
{
    if (player.HasWallAhead(direction, deltaTime, map)) return true;

    // Misma sonda que Player::HasWallAhead pero cubriendo todo el cuerpo por
    // encima de un escalón: la pared (o el lado alto de la escalera) frena al jugador.
    const Rectangle bounds = player.GetBounds();
    const float feetY = bounds.y + bounds.height;
    const float probeWidth = GameConfig::MOVE_SPEED * deltaTime + 2.0f;

    Rectangle probe = { 0.0f, bounds.y, probeWidth, feetY - GameConfig::MAX_STEP_HEIGHT - bounds.y };
    probe.x = (direction > 0.0f) ? bounds.x + bounds.width : bounds.x - probeWidth;

    for (const Structure& structure : structures)
    {
        if (structure.CollidesWith(probe)) return true;
    }

    return false;
}

Structure MainGameState::GetGhostStructure() const
{
    // Solo se usa en modo construcción; el fantasma va centrado en el ratón.
    return Structure(buildType.value_or(StructureType::Floor), GetMousePosition(), buildFlipped);
}

bool MainGameState::CanPlaceStructure(const Structure& structure) const
{
    const Rectangle bounds = structure.GetBounds();

    // Dentro de la pantalla y por encima del agua.
    if (bounds.x < GameConfig::SCREEN_MARGIN || bounds.y < 0.0f ||
        bounds.x + bounds.width > static_cast<float>(GetScreenWidth()) - GameConfig::SCREEN_MARGIN ||
        bounds.y + bounds.height > static_cast<float>(map.getWaterTopY()))
    {
        return false;
    }

    // Sin meterse en el terreno (se permite hundir un poco los bordes para apoyarla).
    const float t = GameConfig::STRUCTURE_TERRAIN_TOLERANCE;
    const Rectangle inner = { bounds.x + t, bounds.y + t, bounds.width - 2.0f * t, bounds.height - 2.0f * t };
    if (map.checkCollision(inner)) return false;

    for (const Player& player : players)
    {
        if (player.IsAlive() && CheckCollisionRecs(bounds, player.GetBounds())) return false;
    }

    for (const Gravestone& gravestone : gravestones)
    {
        if (CheckCollisionRecs(bounds, gravestone.GetBounds())) return false;
    }

    for (const Structure& other : structures)
    {
        if (CheckCollisionRecs(bounds, other.GetBounds())) return false;
    }

    return true;
}

std::optional<Vector2> MainGameState::FindStructureImpact(Vector2 from, Vector2 to, float radius) const
{
    if (structures.empty()) return std::nullopt;

    // Se recorre el tramo del último frame a pasos de un radio: a máxima potencia
    // el proyectil avanza más que el ancho de la pared y la atravesaría.
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float distance = std::sqrt(dx * dx + dy * dy);
    const int steps = std::max(1, static_cast<int>(std::ceil(distance / radius)));

    for (int i = 1; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const Vector2 point = { from.x + dx * t, from.y + dy * t };
        const Rectangle box = { point.x - radius, point.y - radius, radius * 2.0f, radius * 2.0f };

        for (const Structure& structure : structures)
        {
            if (structure.CollidesWith(box)) return point;
        }
    }

    return std::nullopt;
}

void MainGameState::UpdateProjectiles(float deltaTime)
{
    if (!shotActive) return;

    bool anyActive = false;

    for (Projectile& projectile : projectiles)
    {
        if (!projectile.IsActive()) continue;

        projectile.Update(deltaTime);

        if (!projectile.IsActive()) continue;

        // Granada: explota al agotarse la mecha, esté donde esté.
        if (projectile.HasFuse() && projectile.GetFuseTimer() >= projectile.GetFuseTime())
        {
            const Vector2 explosionPosition = projectile.GetPosition();
            projectile.Deactivate();
            ApplyImpact(explosionPosition, projectile);
            continue;
        }

        // Granada parada (en el agua): solo queda esperar la mecha.
        if (projectile.IsResting())
        {
            anyActive = true;
            continue;
        }

        const Vector2 positionNow = projectile.GetPosition();
        const Vector2 previous = projectile.GetPreviousPosition();
        const float radius = projectile.GetRadius();

        if (positionNow.y + radius >= map.getWaterTopY())
        {
            if (projectile.HasFuse())
            {
                // La granada se queda en la superficie y sigue la mecha.
                projectile.Stop(positionNow);
                anyActive = true;
            }
            else
            {
                // El agua se traga el proyectil sin explosión.
                projectile.Deactivate();
            }
            continue;
        }

        const std::optional<Vector2> structureImpact = FindStructureImpact(previous, positionNow, radius);
        if (structureImpact.has_value())
        {
            if (projectile.HasFuse())
            {
                // La granada rebota contra la estructura y sigue la mecha.
                const Vector2 normal = map.getCollisionNormal(*structureImpact, radius);
                projectile.Bounce(*structureImpact, normal,
                                  GameConfig::GRENADE_BOUNCE,
                                  GameConfig::GRENADE_FRICTION,
                                  GameConfig::GRENADE_STOP_SPEED);
                anyActive = true;
            }
            else
            {
                // Las estructuras paran el proyectil: la pared sirve de cobertura.
                projectile.Deactivate();
                ApplyImpact(*structureImpact, projectile);
            }
            continue;
        }

        // Barrido del tramo recorrido: evita que una bala rápida atraviese
        // el terreno o un jugador entre dos frames.
        const float dx = positionNow.x - previous.x;
        const float dy = positionNow.y - previous.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const int steps = std::max(1, static_cast<int>(std::ceil(distance / radius)));

        Vector2 impactPoint = positionNow;
        bool hit = false;
        std::optional<Rectangle> playerBounds;

        for (int i = 1; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const Vector2 point = { previous.x + dx * t, previous.y + dy * t };

            const bool terrainHit = map.checkCollisionProjectile(point, radius);
            if (!terrainHit) playerBounds = FindPlayerImpactBounds(point, radius);

            if (terrainHit || playerBounds.has_value())
            {
                impactPoint = point;
                hit = true;
                break;
            }
        }

        if (hit)
        {
            if (projectile.HasFuse() && playerBounds.has_value())
            {
                // La granada rebota contra el jugador (o la lápida) sin explotar.
                // Se saca de la hitbox para que no se quede atrapada dentro.
                const RectContact contact = GetRectContact(impactPoint, *playerBounds);
                const Vector2 outside = { contact.point.x + contact.normal.x * radius,
                                          contact.point.y + contact.normal.y * radius };
                projectile.Bounce(outside, contact.normal,
                                  GameConfig::GRENADE_BOUNCE,
                                  GameConfig::GRENADE_FRICTION,
                                  GameConfig::GRENADE_STOP_SPEED);
                anyActive = true;
            }
            else if (projectile.HasFuse())
            {
                // La granada rebota o rueda por el terreno y sigue la mecha.
                const Vector2 normal = map.getCollisionNormal(impactPoint, radius);
                projectile.Bounce(impactPoint, normal,
                                  GameConfig::GRENADE_BOUNCE,
                                  GameConfig::GRENADE_FRICTION,
                                  GameConfig::GRENADE_STOP_SPEED);
                anyActive = true;
            }
            else
            {
                projectile.Deactivate();
                ApplyImpact(impactPoint, projectile);
            }
        }
        else if (!projectile.HasFuse() &&
                 (positionNow.x < -radius ||
                  positionNow.x > GetScreenWidth() + radius ||
                  positionNow.y > GetScreenHeight() + radius))
        {
            projectile.Deactivate();
        }
        else if (projectile.GetMaxRange() > 0.0f &&
                 projectile.GetTraveledDistance() >= projectile.GetMaxRange())
        {
            // Se acabó el alcance del arma: el proyectil desaparece.
            projectile.Deactivate();
        }

        if (projectile.IsActive()) anyActive = true;
    }

    // Todos los perdigones han terminado: acaba el disparo.
    if (!anyActive)
    {
        projectiles.clear();
        shotActive = false;

        if (!deathSequence.IsActive() && !CheckGameOver())
        {
            NextTurn();
        }
    }
}

bool MainGameState::CheckPlayerImpact(Vector2 impactPosition, float radius) const
{
    return FindPlayerImpactBounds(impactPosition, radius).has_value();
}

std::optional<Rectangle> MainGameState::FindPlayerImpactBounds(Vector2 impactPosition, float radius) const
{
    for (const Gravestone& gravestone : gravestones)
    {
        const Rectangle bounds = gravestone.GetBounds();
        if (CheckCollisionCircleRec(impactPosition, radius, bounds))
        {
            return bounds;
        }
    }

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        // El proyectil no impacta contra el jugador que lo ha disparado.
        if (i == currentPlayerIndex) continue;
        if (!players[i].IsAlive()) continue;

        // Hitbox de impacto: incluye la cabeza (issue #105).
        const Rectangle bounds = players[i].GetHitBounds();
        if (CheckCollisionCircleRec(impactPosition, radius, bounds))
        {
            return bounds;
        }
    }

    return std::nullopt;
}

void MainGameState::UpdateGravestones(float deltaTime)
{
    for (Gravestone& gravestone : gravestones)
    {
        const Vector2 position = gravestone.GetPosition();
        const float groundY = GetGroundYAt(position.x, GameConfig::GRAVESTONE_WIDTH * 0.5f, position.y);

        gravestone.Update(deltaTime, groundY);
    }

    const float waterTop = static_cast<float>(map.getWaterTopY());
    for (int i = static_cast<int>(gravestones.size()) - 1; i >= 0; --i)
    {
        if (gravestones[i].GetPosition().y >= waterTop)
        {
            gravestones.erase(gravestones.begin() + i);
        }
    }
}

void MainGameState::ProcessDeathEvent(DeathEvent event)
{
    // Ahogado: ni explosión, ni daño al terreno, ni lápida (el render lo hunde y lo desvanece).
    if (event.drowned) return;

    // Posición actual del cuerpo: puede haber caído desde que murió.
    const Player& dead = players[event.playerIndex];
    const Rectangle deadBounds = dead.GetBounds();
    const Vector2 deathPosition = {
        deadBounds.x + deadBounds.width * 0.5f,
        deadBounds.y + deadBounds.height * 0.5f
    };

    // La lapida aparece con la explosion de muerte, a los pies del jugador.
    gravestones.emplace_back(dead.GetPosition());

    Explosion deathExplosion;
    deathExplosion.Activate(deathPosition, true);
    deathExplosions.push_back(deathExplosion);

    map.destroyTerrainAt(deathPosition, deathExplosion.GetRadius());
    DamageStructuresAt(deathPosition, deathExplosion.GetRadius());

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        Player& player = players[i];
        if (player.GetHp() <= 0.0f) continue;

        const Rectangle bounds = player.GetBounds();
        const Vector2 center = {
            bounds.x + bounds.width * 0.5f,
            bounds.y + bounds.height * 0.5f
        };

        const int damage = deathExplosion.CalculateDamage(
            center,
            GameConfig::EXPLOSION_MAX_DAMAGE
        );

        if (damage > 0)
        {
            player.ApplyDamage(static_cast<float>(damage));

            if (player.GetHp() <= 0.0f)
            {
                deathSequence.Add({ player.GetTeam(), i });
            }
        }
    }
}


void MainGameState::DamageStructuresAt(Vector2 center, float radius)
{
    for (Structure& structure : structures)
    {
        const float distance = structure.DistanceTo(center);
        if (distance >= radius) continue;

        // Igual que el daño a jugadores: máximo en el centro y 0 en el borde.
        structure.ApplyDamage(GameConfig::STRUCTURE_EXPLOSION_DAMAGE * (1.0f - distance / radius));
    }

    // Las destruidas desaparecen; lo que tuvieran encima cae solo en el siguiente frame.
    structures.erase(std::remove_if(structures.begin(), structures.end(),
                                    [](const Structure& s) { return s.IsDestroyed(); }),
                     structures.end());
}

void MainGameState::ApplyImpact(Vector2 impactPosition, const Projectile& projectile)
{
    // El proyectil guarda cómo explota, aunque el arma equipada cambie después.
    const float radius = projectile.GetExplosionRadius();
    const int maxDamage = projectile.GetExplosionDamage();

    explosion.Activate(impactPosition, projectile.IsLargeExplosion(), radius);
    map.destroyTerrainAt(impactPosition, radius);
    DamageStructuresAt(impactPosition, radius);

    std::vector<DeathEvent> deaths;

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        Player& player = players[i];
        if (player.GetHp() <= 0.0f) continue;

        // Hitbox de impacto: una explosión que solo alcanza la cabeza también daña (issue #105).
        const Rectangle bounds = player.GetHitBounds();

        // Punto del jugador más cercano a la explosión: un impacto directo
        // cuenta como distancia 0 aunque el centro del jugador esté más lejos.
        const Vector2 closest = {
            std::clamp(impactPosition.x, bounds.x, bounds.x + bounds.width),
            std::clamp(impactPosition.y, bounds.y, bounds.y + bounds.height)
        };

        const int damage = explosion.CalculateDamage(closest, maxDamage);
        if (damage > 0)
        {
            const float hpBefore = player.GetHp();
            player.ApplyDamage(static_cast<float>(damage));
            RewardHit(projectile.GetOwnerTeam(), i, hpBefore - std::max(player.GetHp(), 0.0f));

            if (player.GetHp() <= 0.0f)
            {
                deaths.push_back({ player.GetTeam(), i });
            }
        }
    }

    if (!deaths.empty())
    {
        // Si ya hay una secuencia (varios perdigones), añadimos las muertes nuevas.
        if (deathSequence.IsActive())
        {
            for (const DeathEvent& death : deaths) deathSequence.Add(death);
        }
        else
        {
            deathSequence.Start(deaths);
        }
    }
}

int MainGameState::GetPowerLevelCost(int level, Item item)
{
    return CreditWallet::PowerLevelCost(level, Weapon(item).GetStats().powerLevelBaseCost);
}

void MainGameState::HandlePowerLevelInput(const Player& current)
{
    // El jetpack no dispara: no tiene nivel de potencia ni se cobra nada.
    if (current.GetSelectedItem() == Item::Jetpack)
    {
        powerLevel = 1;
        return;
    }

    const int team = static_cast<int>(current.GetTeam());
    const Item item = current.GetSelectedItem();
    const float wheel = GetMouseWheelMove();

    if (wheel > 0.0f && powerLevel < GameConfig::POWER_LEVEL_MAX)
    {
        if (credits.CanAfford(team, GetPowerLevelCost(powerLevel + 1, item))) ++powerLevel;
    }
    else if (wheel < 0.0f && powerLevel > 1)
    {
        --powerLevel;
    }

    // Al cambiar a un arma más cara el nivel elegido puede dejar de poder
    // pagarse: baja hasta el más alto que se pueda.
    while (powerLevel > 1 && !credits.CanAfford(team, GetPowerLevelCost(powerLevel, item)))
    {
        --powerLevel;
    }
}

void MainGameState::RewardHit(int shooterTeam, int victimIndex, float hpLost)
{
    // Solo paga el daño a jugadores del equipo contrario (sin fuego amigo).
    if (shooterTeam < 0 || hpLost <= 0.0f) return;
    if (static_cast<int>(players[victimIndex].GetTeam()) == shooterTeam) return;

    if (shotDamageDealt.size() != players.size())
        shotDamageDealt.assign(players.size(), 0.0f);

    // Se paga sobre la vida total quitada en este disparo, así varios
    // perdigones sobre el mismo enemigo no cobran más que un solo impacto.
    const float before = shotDamageDealt[victimIndex];
    const float after = before + hpLost;
    shotDamageDealt[victimIndex] = after;

    const float maxHp = GameConfig::PLAYER_MAX_HP;
    const int perHit = GameConfig::CREDITS_PER_HIT;
    const int earned = CreditWallet::CreditsForDamage(after, maxHp, perHit)
                     - CreditWallet::CreditsForDamage(before, maxHp, perHit);
    credits.Earn(shooterTeam, earned);
}

bool MainGameState::CheckGameOver()
{
    bool leftAlive = false;
    bool rightAlive = false;

    for (const Player& player : players)
    {
        if (player.GetHp() <= 0.0f) continue;

        if (player.GetTeam() == Player::Team::Left){
            leftAlive = true;
        }
        else{
            rightAlive = true;
        }
    }

    // La partida continua mientras quede al menos un jugador vivo en cada equipo.
    if (leftAlive && rightAlive)
    {
        return false;
    }

    // Doble KO: empate 
    if (!leftAlive && !rightAlive)
    {
       state_machine->add_state(std::make_unique<GameOverState>(GameOverState::Result::Draw, eventConfig, teamAccessories), true);
       return true;
    }

    GameOverState::Result winner = GameOverState::Result::RightWins;
    if (leftAlive)
    {
        winner = GameOverState::Result::LeftWins;
    }

    state_machine->add_state(std::make_unique<GameOverState>(winner, eventConfig, teamAccessories), true);
    return true;
}

void MainGameState::NextTurn()
{
    std::vector<bool> alive;
    for (const Player& player : players) alive.push_back(player.GetHp() > 0);

    const int roundBefore = rounds.GetRound();
    const int next = rounds.Advance(currentPlayerIndex, alive);

    players[currentPlayerIndex].ClearAim();   // que no se quede en pose de apuntar
    structureMenu.Close();
    inventory.Close();
    buildType.reset();
    structuresPlacedThisTurn = 0;
    powerLevel = 1;

    if (next >= 0) {
        if (rounds.GetRound() != roundBefore)
        {
            inventory.Replenish(rounds.GetRound());
        }

        currentPlayerIndex = next;
        players[next].ResetTurn();
        events.BeginRound(*this, rounds.GetRound());
    }
}

void MainGameState::RequestAbandon()
{
    abandonRequested = true;
}

void MainGameState::RequestRestart()
{
    restartRequested = true;
}


void MainGameState::RenderJetpackFuelBar() const
{
    const Player& current = players[currentPlayerIndex];
    if (!current.IsAlive() || current.GetSelectedItem() != Item::Jetpack) return;

    // sprites.json -> jetpack.fuel_bar: marco 48x10 u y relleno 36x4 u en (9, 3).
    const float scale = 4.0f;   // sprites.json -> "scale"
    const Vector2 fillOffset = { 9.0f, 3.0f };
    // Justo encima de la barra de vida (Player: HP_BAR_OFFSET_Y = 76).
    const float barBottomOffset = 80.0f;

    ResourceManager& resources = ResourceManager::Get();
    const Texture2D frame = resources.GetTexture("assets/sprites/ui/barra_combustible_marco.png", true);
    const Texture2D fill = resources.GetTexture("assets/sprites/ui/barra_combustible_relleno.png", true);
    if (frame.id == 0 || fill.id == 0) return;

    const int team = static_cast<int>(current.GetTeam());
    float fuel = inventory.GetJetpackFuel(team) / 100.0f;
    if (fuel < 0.0f) fuel = 0.0f;
    if (fuel > 1.0f) fuel = 1.0f;

    const Vector2 feet = current.GetPosition();
    const float frameW = static_cast<float>(frame.width) / scale;
    const float frameH = static_cast<float>(frame.height) / scale;
    const Vector2 topLeft = { feet.x - frameW * 0.5f, feet.y - barBottomOffset - frameH };

    DrawTexturePro(frame,
                   { 0.0f, 0.0f, static_cast<float>(frame.width), static_cast<float>(frame.height) },
                   { topLeft.x, topLeft.y, frameW, frameH },
                   { 0.0f, 0.0f }, 0.0f, WHITE);

    // El relleno se recorta en ancho según el combustible (0..1).
    const float fillSrcW = static_cast<float>(fill.width) * fuel;
    if (fillSrcW > 0.0f)
    {
        DrawTexturePro(fill,
                       { 0.0f, 0.0f, fillSrcW, static_cast<float>(fill.height) },
                       { topLeft.x + fillOffset.x, topLeft.y + fillOffset.y,
                         fillSrcW / scale, static_cast<float>(fill.height) / scale },
                       { 0.0f, 0.0f }, 0.0f, WHITE);
    }
}

void MainGameState::RenderHud() const
{
    RenderJetpackFuelBar();

    const Player& current = players[currentPlayerIndex];
    const char* teamName = (current.GetTeam() == Player::Team::Left) ? "IZQUIERDA" : "DERECHA";

    DrawText(TextFormat("Ronda: %d", rounds.GetRound()), GetScreenWidth() - 180, 20, 24, DARKGRAY);
    DrawText(TextFormat("Turno: equipo %s", teamName), 20, 20, 24, DARKGRAY);
    DrawText(TextFormat("Movimiento restante: %.0f px", current.GetRemainingMove()), 20, 50, 18, GRAY);

    // Objeto equipado y cantidad del equipo.
    const int team = static_cast<int>(current.GetTeam());
    const Item item = current.GetSelectedItem();
    if (ItemIsInfinite(item))
    {
        DrawText(TextFormat("Objeto: %s", ItemName(item)),
                 GetScreenWidth() - 240, 50, 18, DARKGRAY);
    }
    else
    {
        DrawText(TextFormat("Objeto: %s (x%d)", ItemName(item), inventory.GetAmount(item, team)),
                 GetScreenWidth() - 240, 50, 18, DARKGRAY);
    }

    // Créditos del equipo en turno (issue #94), debajo del objeto equipado.
    DrawText(TextFormat("Créditos: %d", credits.Get(team)),
             GetScreenWidth() - 240, 76, 18, GOLD);

    // Nivel de potencia mientras se apunta (el jetpack no dispara).
    if (current.IsAiming() && item != Item::Jetpack)
    {
        const int cost = GetPowerLevelCost(powerLevel, item);
        const char* costText = cost > 0 ? TextFormat("%d cr", cost) : "gratis";
        const char* levelText = TextFormat("Potencia: nivel %d/%d (%s)",
                                           powerLevel, GameConfig::POWER_LEVEL_MAX, costText);
        const char* hintText = "Rueda del ratón: cambiar nivel";
        // Alineados a la derecha para que no se salgan de la pantalla.
        DrawText(levelText, GetScreenWidth() - 20 - MeasureText(levelText, 18), 100, 18,
                 powerLevel > 1 ? ORANGE : DARKGRAY);
        DrawText(hintText, GetScreenWidth() - 20 - MeasureText(hintText, 14), 122, 14, GRAY);
    }

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        const char* name = (players[i].GetTeam() == Player::Team::Left) ? "IZQ" : "DER";
        const Color color = (players[i].GetTeam() == Player::Team::Left) ? BLUE : RED;
        DrawText(TextFormat("%s: %.0f HP", name, players[i].GetHp()), 20, 76 + i * 24, 18, color);
    }

    
    const float lastShotY = 76.0f + static_cast<float>(players.size()) * 24.0f + 4.0f;
    if (pendingShot.has_value())
    {
        const ShotData& shot = *pendingShot;
        DrawText(TextFormat("Ultimo disparo [feat/proyectile]: origen (%.0f, %.0f), angulo %.0f, potencia %.0f",
                            shot.origin.x, shot.origin.y, shot.angleDeg, shot.power),
                 20, lastShotY, 18, MAROON);
    }
    

    if (buildType.has_value())
    {
        DrawText(TextFormat("Construyendo: %s  (click: colocar | R: voltear | clic dcho. o ESC: cancelar)",
                            Structure::GetName(*buildType)),
                 20, GetScreenHeight() - 82, 18, MAROON);
    }
    else if (!CanBuildThisTurn())
    {
        DrawText("Ya has colocado la estructura de este turno", 20, GetScreenHeight() - 82, 18, GRAY);
    }

    DrawText("Raton: apuntar | Click: disparar | E: estructuras | TAB/I: inventario | ENTER: pasar turno",
             20, GetScreenHeight() - 56, 18, GRAY);
    DrawText("A/D o Flechas: mover | W: saltar | ESC: pausa",
              20, GetScreenHeight() - 30, 18, DARKGRAY);
}

void MainGameState::DrawBackground() const
{
    const Texture2D background =
        ResourceManager::Get().GetTexture("assets/sprites/environment/background.png");

    if (background.id != 0)
    {
        const float screenWidth  = GetScreenWidth();
        const float screenHeight = GetScreenHeight();
        const float textureWidth  = background.width;
        const float textureHeight = background.height;

        float scale = screenWidth / textureWidth;
        const float scaleY = screenHeight / textureHeight;

        if (scaleY > scale)
        {
            scale = scaleY;
        }

        const float drawWidth  = textureWidth * scale;
        const float drawHeight = textureHeight * scale;
        const float drawX      = (screenWidth - drawWidth) * 0.5f;

        DrawTexturePro(
            background,
            { 0.0f, 0.0f, textureWidth, textureHeight },
            { drawX, 0.0f, drawWidth, drawHeight },
            { 0.0f, 0.0f },
            0.0f,
            WHITE
        );
    }
}

void MainGameState::render()
{
    map.updateWaterLayer();

    BeginDrawing();

        ClearBackground(SKYBLUE);
        DrawBackground();
   		map.draw();

        for (const Structure& structure : structures)
        {
            structure.Render(structure.GetDamageTint());
        }

        for (const Gravestone& gravestone : gravestones)
        {
            gravestone.Render();
        }

        for (int i = 0; i < static_cast<int>(players.size()); ++i)
        {
            const float drownProgress = deathSequence.DrownProgress(i);
            if (drownProgress >= 0.0f) players[i].RenderDrowning(drownProgress);
            else if (!deathSequence.HasExploded(i)) players[i].Render();
        }

        // Agua semitransparente encima: lo sumergido se ve a través.
        map.drawWaterOverlay();

        if (!shotActive && !deathSequence.IsActive() && !events.IsActive() &&
            !IsChoosingStructure() && !inventory.IsOpen() &&
            players[currentPlayerIndex].IsAlive())
        {
            const Player& current = players[currentPlayerIndex];
            const Weapon weapon(current.GetSelectedItem());
            const float radius = weapon.GetStats().projectileRadius;

            current.RenderAim();
            // Se corta donde el proyectil real chocaría con una estructura.
            current.RenderTrajectory(GetGroundY(), [this, radius](Vector2 from, Vector2 to) {
                return FindStructureImpact(from, to, radius).has_value();
            });
        }

        if (buildType.has_value() && !shotActive && !events.IsActive() &&
            !deathSequence.IsActive())
        {
            // Fantasma: verde si se puede colocar ahí, rojo si no.
            const Structure ghost = GetGhostStructure();
            const bool valid = CanPlaceStructure(ghost);
            const Color tint = valid ? Color{ 160, 255, 160, 170 } : Color{ 255, 120, 120, 170 };
            ghost.Render(tint);
            DrawRectangleLinesEx(ghost.GetBounds(), 2.0f, valid ? DARKGREEN : RED);
        }

        for (const Projectile& projectile : projectiles)
        {
            projectile.Render();
        }

        explosion.Render();
        for (const Explosion& deathExplosion : deathExplosions)
        {
            deathExplosion.Render();
        }

        events.Render();
        RenderHud();
        structureMenu.Render();
        deathSequence.RenderMessage();
        inventory.Render(players[currentPlayerIndex], credits);

    EndDrawing();
	
}

void MainGameState::unloadResources()
{
    map.unloadTerrain();
}

Vector2 MainGameState::GetUfoTarget() const
{
    const int centerX = GetScreenWidth() / 2;
    const int waterY = map.getWaterTopY();

    for (int offset = 0; offset < centerX; ++offset)
    {
        int x = centerX - offset;
        int y = map.getGroundYAt(x, 0);

        if (y < waterY)
            return {static_cast<float>(x), static_cast<float>(y)};

        x = centerX + offset;
        y = map.getGroundYAt(x, 0);

        if (y < waterY)
            return {static_cast<float>(x), static_cast<float>(y)};
    }

    return {static_cast<float>(centerX),
            static_cast<float>(waterY)};
}

void MainGameState::ApplyEventBlast(Vector2 center, float radius, float damage)
{
    Explosion eventExplosion;
    eventExplosion.Activate(center, true, radius);
    deathExplosions.push_back(eventExplosion);
    map.destroyTerrainAt(center, radius);
    DamageStructuresAt(center, radius);
    std::vector<DeathEvent> deaths;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        Player& player = players[i];
        if (!player.IsAlive() || !CheckCollisionCircleRec(center, radius, player.GetHitBounds())) continue;
        player.ApplyDamage(damage);
        if (!player.IsAlive()) deaths.push_back({player.GetTeam(), i});
    }
    if (!deaths.empty()) {
        eventDeaths = true;
        if (deathSequence.IsActive()) {
            for (const auto& death : deaths) deathSequence.Add(death);
        } else deathSequence.Start(deaths);
    }
}

float MainGameState::WaterRiseForRound(int round, int startRound) const
{
    return map.waterRiseForRound(round, startRound);
}

void MainGameState::RaiseWater(float pixels)
{
    map.raiseWater(pixels);
    DrownPlayersInWater();
}

// Mata a los jugadores vivos que están en el agua y lanza su secuencia de
// muerte como ahogamiento. Sirve tanto si el agua sube como si el jugador cae a ella.
void MainGameState::DrownPlayersInWater()
{
    std::vector<DeathEvent> deaths;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        Player& player = players[i];
        if (player.IsAlive() && player.GetPosition().y >= map.getWaterTopY()) {
            player.ApplyDamage(GameConfig::PLAYER_MAX_HP);
            deaths.push_back({player.GetTeam(), i, true});
        }
    }
    if (deaths.empty()) return;

    if (deathSequence.IsActive()) {
        // Se suman a la secuencia en curso sin cambiar cómo acaba el turno:
        // si la lanzó un disparo, el turno tiene que pasar igualmente.
        for (const auto& death : deaths) deathSequence.Add(death);
    } else {
        // Muerte fuera del disparo: el turno solo pasa si muere el actual.
        eventDeaths = true;
        deathSequence.Start(deaths);
    }
}

bool MainGameState::AirstrikeHitsWater(Vector2 position) const
{
    return position.y >= map.getWaterTopY();
}

bool MainGameState::AirstrikeHits(Vector2 position) const
{
    if (map.checkCollisionProjectile(position, 4)) return true;
    if (FindStructureImpact(position, position, 4).has_value()) return true;
    for (const auto& player : players)
        if (player.IsAlive() && CheckCollisionCircleRec(position, 4, player.GetHitBounds())) return true;
    return false;
}
