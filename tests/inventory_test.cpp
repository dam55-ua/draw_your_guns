#include <Inventory.hpp>
#include <cassert>

int main()
{
    Inventory inventory;
    inventory.Reset();

    // Agotar munición no afecta al otro equipo ni permite cantidades negativas.
    inventory.Consume(Item::Grenade, 0);
    assert(inventory.GetAmount(Item::Grenade, 0) == 1);
    inventory.Consume(Item::Grenade, 0);
    inventory.Consume(Item::Grenade, 0);
    assert(inventory.GetAmount(Item::Grenade, 0) == 0);
    assert(inventory.GetAmount(Item::Grenade, 1) == 2);
    inventory.Consume(Item::Pistol, 0);
    assert(ItemIsInfinite(Item::Pistol) && inventory.GetAmount(Item::Pistol, 0) == -1);

    // Cada cinco rondas se repone el mínimo, sin acumular munición.
    inventory.Replenish(4);
    assert(inventory.GetAmount(Item::Grenade, 0) == 0);
    inventory.Replenish(5);
    assert(inventory.GetAmount(Item::Grenade, 0) == 1);
    assert(inventory.GetAmount(Item::Grenade, 1) == 2);

    inventory.ConsumeJetpackFuel(1, 25.5f);
    assert(inventory.GetJetpackFuel(1) == 74.5f);
    inventory.RefillJetpackFuel(1, -5.0f);
    assert(inventory.GetJetpackFuel(1) == 74.5f);
    inventory.ConsumeJetpackFuel(1, 100.0f);
    assert(inventory.GetJetpackFuel(1) == 0);
    assert(inventory.GetJetpackFuel(0) == 100);
    inventory.RefillJetpackFuel(1, 120.0f);
    assert(inventory.GetJetpackFuel(1) == 100);

    inventory.Consume(Item::Bazooka, 1);
    inventory.ConsumeJetpackFuel(0, 60);
    inventory.Reset();
    assert(inventory.GetAmount(Item::Bazooka, 1) == 1);
    assert(inventory.GetAmount(Item::Grenade, 0) == 2);
    assert(inventory.GetJetpackFuel(0) == 100);
}
