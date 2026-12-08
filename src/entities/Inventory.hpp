#pragma once
#include <raylib.h>

// Objetos del inventario compartido por equipo.
enum class Item
{
    Bazooka,
    Pistol,
    Shotgun,
    Sniper,
    Jetpack,
    Grapple,
    Count
};

constexpr int ITEM_COUNT = static_cast<int>(Item::Count);

inline const char* ItemName(Item item)
{
    switch (item)
    {
        case Item::Bazooka: return "Bazooka";
        case Item::Pistol:  return "Pistola";
        case Item::Shotgun: return "Escopeta";
        case Item::Sniper:  return "Franco";
        case Item::Jetpack: return "Jetpack";
        case Item::Grapple: return "Gancho";
        default:            return "";
    }
}

inline const char* ItemShortName(Item item)
{
    switch (item)
    {
        case Item::Bazooka: return "BAZ";
        case Item::Pistol:  return "PIS";
        case Item::Shotgun: return "ESC";
        case Item::Sniper:  return "FRA";
        case Item::Jetpack: return "JET";
        case Item::Grapple: return "GAN";
        default:            return "";
    }
}

inline const char* ItemTexturePath(Item item)
{
    switch (item)
    {
        case Item::Bazooka: return "assets/sprites/weapons/bazoca.png";
        case Item::Pistol:  return "assets/sprites/weapons/pistola.png";
        case Item::Shotgun: return "assets/sprites/weapons/escopeta.png";
        case Item::Sniper:  return "assets/sprites/weapons/francotirador.png";
        default:            return nullptr;
    }
}

inline bool ItemIsInfinite(Item item)
{
    return item == Item::Pistol || item == Item::Shotgun || item == Item::Sniper;
}

class Player;

// Inventario compartido por equipo + rueda de selección.
class Inventory
{
    public:
        void Load();
        void Reset();

        bool IsOpen() const { return open; }
        void Open(const Player& player);
        void Close();
        void Update(Player& player);
        void Render(const Player& player) const;

        void Replenish(int round);
        int GetAmount(Item item, int team) const;

    private:
        bool open = false;
        int hovered = -1;

        int bazookaAmmo[2] = { 1, 1 };
        float jetpackFuel[2] = { 100.0f, 100.0f };
        int grappleUses[2] = { 3, 3 };
        bool jetpackRecharged[2] = { false, false };

        Texture2D wheelTexture = {};
};
