#include <Map.hpp>
#include <cassert>

int main()
{
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000, 700, "map destruction");
    {
        Map map(1000, 700);
        map.generateTerrain();
        // Bajo la base plana, la altura no depende de la generación aleatoria.
        const Rectangle base = map.getSpawnBases().front().getBase();
        const Vector2 center = {base.x + base.width / 2, base.y + 30};
        auto solid = [&](float dx, float dy) {
            return map.checkCollision({center.x + dx, center.y + dy, 1, 1});
        };
        assert(solid(0, 0) && map.checkCollisionProjectile(center, 2));
        map.destroyTerrainAt(center, 0);
        map.destroyTerrainAt(center, -5);
        assert(solid(0, 0));

        // El círculo incluye su borde, pero deja intactas las esquinas del cuadrado.
        map.destroyTerrainAt(center, 10);
        assert(!solid(0, 0) && !solid(6, 8) && !solid(-10, 0));
        assert(solid(8, 8) && solid(11, 0));
        assert(!map.checkCollisionProjectile(center, 2));
        assert(map.checkCollisionProjectile(center, 12));
        assert(map.getGroundYAt(center.x, center.y) == center.y + 11);

        // Repetir el impacto no amplía el hueco. Otro impacto puede solaparse.
        map.destroyTerrainAt(center, 10);
        assert(solid(11, 0));
        map.destroyTerrainAt({center.x + 8, center.y}, 5);
        assert(!solid(11, 0) && solid(14, 0));
    }
    CloseWindow();
}
