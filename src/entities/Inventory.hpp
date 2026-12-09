#pragma once
#include <raylib.h>

// Objetos del inventario compartido por equipo.
enum class Item
{
    Bazooka,
    Pistol,
    Shotgun,
    Sniper,
    Grenade,
    Jetpack,
    Count
};

constexpr int ITEM_COUNT = static_cast<int>(Item::Count);

// Datos de cada objeto. Se definen en Inventory.cpp con una tabla.
const char* ItemName(Item item);
const char* ItemTexturePath(Item item);
bool ItemIsInfinite(Item item);

class Player;

// Inventario compartido por equipo + rueda de selección.
class Inventory
{
    public:
        // Carga la textura de la rueda y los iconos de las armas.
        void Load();
        // Recursos iniciales de ambos equipos.
        void Reset();

        bool IsOpen() const;
        void Open(const Player& player);
        void Close();
        // Lee el ratón y equipa el objeto al soltar TAB/I o hacer clic.
        void Update(Player& player);
        // Dibuja la rueda, los iconos, los contadores y el resaltado.
        void Render(const Player& player) const;

        // Repone munición/fuel al cambiar de ronda.
        void Replenish(int round);
        int GetAmount(Item item, int team) const;
        // Gasta una unidad de un objeto limitado (bazooka, granada).
        void Consume(Item item, int team);
        // Combustible del jetpack (0..100) y gasto continuo mientras se impulsa.
        float GetJetpackFuel(int team) const;
        void ConsumeJetpackFuel(int team, float amount);

    private:
        bool IsAvailable(Item item, int team) const;

        bool open = false;
        int hovered = -1;

        // Índice 0 = equipo izquierdo, 1 = equipo derecho.
        int bazookaAmmo[2] = { 1, 1 };
        int grenadeAmmo[2] = { 2, 2 };
        float jetpackFuel[2] = { 100.0f, 100.0f };
        bool jetpackRecharged[2] = { false, false };

        Texture2D wheelTexture = {};
        Texture2D itemTextures[ITEM_COUNT] = {};
};
