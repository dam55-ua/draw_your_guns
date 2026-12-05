#include <MainGameState.hpp>
#include <GameOverState.hpp>
#include <PauseState.hpp>
#include <StateMachine.hpp>
#include <ResourceManager.hpp>
#include <raylib.h>
#include <memory>

MainGameState::MainGameState(MapEventConfig config): players{}, projectile(), explosion(), currentPlayerIndex(0), eventConfig(config), events(config), pendingShot(std::nullopt), 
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

    resources.GetTexture( "assets/sprites/projectiles/misil.png" );

    resources.GetTexture( "assets/sprites/weapons/bazoca.png" );

    resources.GetTexture( "assets/sprites/structures/lapida.png" );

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
        players.emplace_back(Player::Team::Right, Vector2{ b1.x + b1.width * t, b1.y });
    }

    gravestones.clear();

    projectile = Projectile();
    explosion = Explosion();

    currentPlayerIndex = 0;
    rounds.Reset(static_cast<int>(players.size()));
    pendingShot = std::nullopt;
    players[currentPlayerIndex].ResetTurn();
    events.BeginRound(*this, rounds.GetRound());
}

void MainGameState::ClampPlayerBounds(Player& player, float& minX, float& maxX) const
{
    minX = GameConfig::SCREEN_MARGIN + GameConfig::PLAYER_WIDTH * 0.5f;
    maxX = static_cast<float>(GetScreenWidth()) - GameConfig::SCREEN_MARGIN - GameConfig::PLAYER_WIDTH * 0.5f;

    // Ningun jugador puede cruzar la zona de separacion minima con su enemigo.
    const float minSeparation = static_cast<float>(GetScreenWidth()) * GameConfig::MIN_SEPARATION_RATIO;
    for (const Player& other : players)
    {
        if (&other == &player) continue;
        if (!other.IsAlive()) continue;
        if (other.GetTeam() == player.GetTeam()) continue;   // la separacion minima solo aplica contra el equipo enemigo

        if (player.GetTeam() == Player::Team::Left)
        {
            const float enemyMinX = other.GetPosition().x - minSeparation;
            if (enemyMinX < maxX) maxX = enemyMinX;
        }
        else
        {
            const float enemyMaxX = other.GetPosition().x + minSeparation;
            if (enemyMaxX > minX) minX = enemyMaxX;
        }
    }

    if (minX > maxX) minX = maxX;
	
}

void MainGameState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        state_machine->add_state(std::make_unique<PauseState>(*this), false);
        return;
    }
    if (projectile.IsActive() || events.IsActive()) return;

    Player& current = players[currentPlayerIndex];
    if (!current.IsAlive()) return;

    if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) current.Jump();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && current.IsAiming())
    {
        pendingShot = current.BuildShot();
        projectile.Launch(*pendingShot);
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
        state_machine->add_state(std::make_unique<MainGameState>(eventConfig), true);
        return;
    }

    if (abandonRequested)
    {
        // Abandona el equipo del jugador actual: gana el rival.
        const Player::Team currentTeam = players[currentPlayerIndex].GetTeam();
        GameOverState::Result winner =  GameOverState::Result::LeftWins;
        if (currentTeam == Player::Team::Left)
            winner = GameOverState::Result::RightWins;

        state_machine->add_state(std::make_unique<GameOverState>(winner, eventConfig), true);
        return;
    }

    if (events.IsActive())
    {
        events.Update(*this, deltaTime);
        UpdateGravestones(deltaTime);
        return;
    }

    Player& current = players[currentPlayerIndex];

    if (!projectile.IsActive() && !deathSequence.IsActive())
    {
        float direction = 0.0f;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  direction -= 1.0f;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) direction += 1.0f;

        if (direction != 0.0f)
        {
            float minX = 0.0f;
            float maxX = 0.0f;
            ClampPlayerBounds(current, minX, maxX);

            if (!current.HasWallAhead(direction, deltaTime, map))
            {
                const Rectangle currentBounds = current.GetBounds();

                Rectangle nextBounds = currentBounds;
                nextBounds.x += direction * GameConfig::MOVE_SPEED * deltaTime;

                bool blocked = false;
                for (const Gravestone& gravestone : gravestones)
                {
                    const Rectangle grave = gravestone.GetBounds();

                    // Si ya esta solapado, no le bloqueamos.
                    if (CheckCollisionRecs(currentBounds, grave)) continue;

                    if (CheckCollisionRecs(nextBounds, grave))
                    {
                        blocked = true;
                        break;
                    }
                }

                if (!blocked)
                {
                    current.Move(direction, deltaTime, minX, maxX);
                }
            }
        }

        current.UpdateAim(GetMousePosition());
    }

    for (Player& player : players)
    {
        const Vector2 position = player.GetPosition();
        float groundY = static_cast<float>(
            map.getGroundYAt(position.x, position.y)
        );

        const Rectangle bounds = player.GetBounds();
        for (const Gravestone& gravestone : gravestones)
        {
            const Rectangle grave = gravestone.GetBounds();

            const bool overlapsX = bounds.x < grave.x + grave.width &&
                                   bounds.x + bounds.width > grave.x;
            if (!overlapsX) continue;

            // La lapida hace de suelo si el jugador viene desde arriba.
            if (bounds.y + bounds.height <= grave.y + 2.0f && grave.y < groundY)
            {
                groundY = grave.y;
            }
        }

        player.Update(deltaTime, groundY);

        if (player.GetHp() > 0.0f &&
            player.GetPosition().y >= static_cast<float>(map.getWaterTopY()))
        {
            player.ApplyDamage(GameConfig::PLAYER_MAX_HP);
            if (!deathSequence.IsActive())
            {
                if (CheckGameOver())
                {
                    return;
                }
            }
        }
    }

    if (!deathSequence.IsActive())
    {
        if (CheckGameOver()) return;

        if (!projectile.IsActive() && players[currentPlayerIndex].GetHp() <= 0)
        {
            NextTurn();
        }
    }

    projectile.Update(deltaTime);

    if (projectile.IsActive())
    {
        const Vector2 positionNow = projectile.GetPosition();
        const float radius = projectile.GetRadius();

        if (map.checkCollisionProjectile(positionNow, radius))
        {
            ResolveImpact(positionNow);
        }
        else if (CheckPlayerImpact(positionNow))
        {
            ResolveImpact(positionNow);
        }
        else if (positionNow.x < -radius ||
                 positionNow.x > GetScreenWidth() + radius ||
                 positionNow.y > GetScreenHeight() + radius)
        {
            projectile.Deactivate();
            NextTurn();
        }
    }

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
                NextTurn();
            }
        }
    }

    UpdateGravestones(deltaTime);
}

bool MainGameState::CheckPlayerImpact(Vector2 impactPosition) const
{
    const float radius = projectile.GetRadius();

    for (const Gravestone& gravestone : gravestones)
    {
        if (CheckCollisionCircleRec(impactPosition, radius, gravestone.GetBounds()))
        {
            return true;
        }
    }

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        // El proyectil no impacta contra el jugador que lo ha disparado.
        if (i == currentPlayerIndex) continue;
        if (!players[i].IsAlive()) continue;

        if (CheckCollisionCircleRec(impactPosition, radius, players[i].GetBounds()))
        {
            return true;
        }
    }

    return false;
}

void MainGameState::UpdateGravestones(float deltaTime)
{
    for (Gravestone& gravestone : gravestones)
    {
        const Vector2 position = gravestone.GetPosition();
        const float groundY = static_cast<float>(
            map.getGroundYAt(position.x, position.y)
        );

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
    // La lapida aparece con la explosion de muerte.
    gravestones.emplace_back(Vector2{
        event.position.x,
        event.position.y + GameConfig::PLAYER_HEIGHT * 0.5f
    });

    Explosion deathExplosion;
    deathExplosion.Activate(event.position);
    deathExplosions.push_back(deathExplosion);

    map.destroyTerrainAt(event.position, deathExplosion.GetRadius());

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
                deathSequence.Add({ player.GetTeam(), center, i });
            }
        }
    }
}


void MainGameState::ResolveImpact(Vector2 impactPosition)
{
    projectile.Deactivate();
    explosion.Activate(impactPosition);

    map.destroyTerrainAt(impactPosition, explosion.GetRadius());

    std::vector<DeathEvent> deaths;

    for (int i = 0; i < static_cast<int>(players.size()); ++i)
    {
        Player& player = players[i];
        if (player.GetHp() <= 0.0f) continue;

        const Rectangle bounds = player.GetBounds();
        const Vector2 center = {
            bounds.x + bounds.width * 0.5f,
            bounds.y + bounds.height * 0.5f
        };

        const int damage = explosion.CalculateDamage(
            center,
            GameConfig::EXPLOSION_MAX_DAMAGE
        );

        if (damage > 0)
        {
            player.ApplyDamage(static_cast<float>(damage));

            if (player.GetHp() <= 0.0f)
            {
                deaths.push_back({ player.GetTeam(), center, i });
            }
        }
    }

    if (deaths.empty())
    {
        if (!CheckGameOver())
        {
            NextTurn();
        }
    }
    else
    {
        deathSequence.Start(deaths);
    }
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
       state_machine->add_state(std::make_unique<GameOverState>(GameOverState::Result::Draw, eventConfig), true);
       return true;
    }

    GameOverState::Result winner = GameOverState::Result::RightWins;
    if (leftAlive)
    {
        winner = GameOverState::Result::LeftWins;
    }

    state_machine->add_state(std::make_unique<GameOverState>(winner, eventConfig), true);
    return true;
}

void MainGameState::NextTurn()
{
    std::vector<bool> alive;
    for (const Player& player : players) alive.push_back(player.GetHp() > 0);
    const int next = rounds.Advance(currentPlayerIndex, alive);
    if (next >= 0) {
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


void MainGameState::RenderHud() const
{
    const Player& current = players[currentPlayerIndex];
    const char* teamName = (current.GetTeam() == Player::Team::Left) ? "IZQUIERDA" : "DERECHA";

    DrawText(TextFormat("Ronda: %d", rounds.GetRound()), GetScreenWidth() - 180, 20, 24, DARKGRAY);
    DrawText(TextFormat("Turno: equipo %s", teamName), 20, 20, 24, DARKGRAY);
    DrawText(TextFormat("Movimiento restante: %.0f px", current.GetRemainingMove()), 20, 50, 18, GRAY);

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
    

    DrawText("Raton: apuntar | Click: disparar | ENTER: pasar turno",
             20, GetScreenHeight() - 56, 18, GRAY);
    DrawText("A/D o Flechas: mover | W: saltar | ESC: pausa",
              20, GetScreenHeight() - 30, 18, DARKGRAY);
}

void MainGameState::render()
{
    BeginDrawing();

        ClearBackground(SKYBLUE);
   		map.draw();

        for (const Gravestone& gravestone : gravestones)
        {
            gravestone.Render();
        }

        for (int i = 0; i < static_cast<int>(players.size()); ++i)
        {
            if (deathSequence.HasExploded(i)) continue;
            players[i].Render();
        }

        if (!projectile.IsActive() && !deathSequence.IsActive() && !events.IsActive() &&
            players[currentPlayerIndex].IsAlive())
        {
            const Player& current = players[currentPlayerIndex];
            current.RenderAim();
            current.RenderTrajectory(GetGroundY());
        }

        projectile.Render();
        explosion.Render();
        for (const Explosion& deathExplosion : deathExplosions)
        {
            deathExplosion.Render();
        }

        events.Render();
        RenderHud();
        deathSequence.RenderMessage();

    EndDrawing();
	
}

void MainGameState::unloadResources()
{
    map.unloadTerrain();
}
