#include <Projectile.hpp>
#include <cassert>
#include <cmath>

int main()
{
    Projectile projectile;
    assert(!projectile.IsActive());
    projectile.Configure(nullptr, 2, 8, 0, 3);
    ShotData shot;
    shot.origin = {10, 20};
    shot.velocity = {6, 4};
    shot.gravity = 8;
    shot.power = 1;
    projectile.Launch(shot);
    assert(projectile.IsActive() && projectile.HasFuse());

    // En medio segundo avanza 3 en X y 4 en Y por efecto de la gravedad.
    projectile.Update(0.5f);
    assert(projectile.GetPreviousPosition().x == 10 && projectile.GetPreviousPosition().y == 20);
    assert(projectile.GetPosition().x == 13 && projectile.GetPosition().y == 24);
    assert(projectile.GetVelocity().y == 8);
    assert(std::fabs(projectile.GetTraveledDistance() - 5) < 0.001f);

    // El impacto invierte la componente normal y la fricción reduce ambas.
    projectile.Bounce({13, 24}, {0, -1}, 0.5f, 0.5f, 1);
    assert(projectile.GetVelocity().x == 3 && projectile.GetVelocity().y == -2);
    assert(!projectile.IsResting());
    projectile.Update(0.5f);
    projectile.Bounce(projectile.GetPosition(), {0, -1}, 0.5f, 0.5f, 2);
    assert(projectile.IsResting() && projectile.IsActive());
    const Vector2 stopped = projectile.GetPosition();
    projectile.Update(0.5f);
    assert(projectile.GetPosition().x == stopped.x && projectile.GetPosition().y == stopped.y);
    assert(projectile.GetFuseTimer() == 1.5f);

    projectile.Deactivate();
    projectile.Update(1);
    assert(!projectile.IsActive() && projectile.GetFuseTimer() == 1.5f);
    projectile.Launch(shot);
    assert(projectile.IsActive() && !projectile.IsResting());
    assert(projectile.GetTraveledDistance() == 0 && projectile.GetFuseTimer() == 0);
    projectile.Update(0.5f);
    assert(projectile.GetPosition().y == 24);
}
