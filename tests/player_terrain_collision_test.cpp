#include <Map.hpp>
#include <Player.hpp>
#include <cassert>

int main()
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000, 700, "player terrain collision");
    {
        // La base es plana incluso cuando cambia el resto del mapa.
        MapConfig config;
        config.baseWidthPercent = 25;
        Map map(1000, 700, config);
        map.generateTerrain();
        const float surface = map.getSpawnBases()[0].getBase().y;
        const float dt = 1.0f / 60;
        auto update = [&](Player& player) {
            const Vector2 feet = player.GetPosition();
            player.Update(dt, map.getGroundYAt(feet.x, feet.y), map);
            assert(!map.checkCollision(player.GetBounds()));
        };

        Player walker(Player::Team::Left, {100, surface});
        walker.ResetTurn();
        walker.Move(1, dt, 0, 1000, map);
        update(walker);
        assert(walker.GetPosition().x > 100 && walker.GetPosition().y == surface);
        walker.Jump();
        update(walker);
        assert(walker.GetPosition().y < surface);
        for (int i = 0; i < 60; ++i) update(walker);
        assert(walker.GetPosition().y == surface);

        // Cavidad bajo una capa de terreno intacta.
        const Vector2 center = {100, surface + 80};
        map.destroyTerrainAt(center, 50);
        const Vector2 inside = {center.x, center.y + GameConfig::PLAYER_HEIGHT / 2};
        Player falling(Player::Team::Left, inside);
        falling.ResetTurn();
        for (int i = 0; i < 60; ++i)
        {
            falling.Move(1, dt, 0, 1000, map);
            update(falling);
        }
        assert(falling.GetPosition().x > center.x && falling.GetPosition().x < center.x + 50);
        assert(falling.GetPosition().y > center.y);

        for (bool jetpack : {false, true})
        {
            Player rising(Player::Team::Left, inside);
            if (!jetpack) rising.Jump();
            for (int i = 0; i < 60; ++i)
            {
                if (jetpack) rising.Thrust();
                update(rising);
                assert(rising.GetBounds().y >= center.y - 50);
            }
        }
    }
    CloseWindow();
}
