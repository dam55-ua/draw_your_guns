#pragma once
#include <raylib.h>
#include <CreditWallet.hpp>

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
// Precio en créditos de una unidad comprada desde la rueda; 0 = no se compra.
int ItemPrice(Item item);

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
        // Un clic en un objeto agotado lo compra si el equipo tiene créditos.
        void Update(Player& player, CreditWallet& wallet);
        // Dibuja la rueda, los iconos, los contadores, los precios y el resaltado.
        void Render(const Player& player, const CreditWallet& wallet) const;

        // Reposición gratuita al cambiar de ronda: cada 5 rondas, la munición
        // agotada vuelve a 1 (no se acumula). Lo demás se compra con créditos.
        void Replenish(int round);
        int GetAmount(Item item, int team) const;
        // Gasta una unidad de un objeto limitado (bazooka, granada).
        void Consume(Item item, int team);
        // Combustible del jetpack (0..100) y gasto continuo mientras se impulsa.
        float GetJetpackFuel(int team) const;
        void ConsumeJetpackFuel(int team, float amount);
        // Añade combustible al jetpack sin pasar de 100 (depósito lleno).
        void RefillJetpackFuel(int team, float amount);

    private:
        bool IsAvailable(Item item, int team) const;
        // Agotado, comprable y con saldo suficiente.
        bool CanBuy(Item item, int team, const CreditWallet& wallet) const;
        // Compra una unidad si CanBuy; devuelve si se ha comprado.
        bool TryBuy(Item item, int team, CreditWallet& wallet);

        bool open = false;
        int hovered = -1;

        // Índice 0 = equipo izquierdo, 1 = equipo derecho.
        int bazookaAmmo[2] = { 1, 1 };
        int grenadeAmmo[2] = { 2, 2 };
        float jetpackFuel[2] = { 100.0f, 100.0f };

        Texture2D wheelTexture = {};
        Texture2D itemTextures[ITEM_COUNT] = {};
};
