#include "Inventory.hpp"
#include <AudioManager.hpp>
#include <Player.hpp>
#include <ResourceManager.hpp>
#include <cmath>
#include <I18N.hpp>

// La tabla sigue el mismo orden que el enum Item.
struct ItemInfo
{
    const char* texture;
    bool infinite;
};

static const ItemInfo ITEM_INFO[ITEM_COUNT] =
{
    { "assets/sprites/weapons/bazoca.png", false },
    { "assets/sprites/weapons/pistola.png", true },
    { "assets/sprites/weapons/escopeta.png", true },
    { "assets/sprites/weapons/francotirador.png", true },
    { "assets/sprites/weapons/granada.png", false },
    { "assets/sprites/ui/icono_jetpack.png", false },
};

const char* ItemName(Item item)
{
    switch (item)
    {
        case Item::Bazooka: return _("Bazooka");
        case Item::Pistol:  return _("Pistol");
        case Item::Shotgun: return _("Shotgun");
        case Item::Sniper:  return _("Sniper");
        case Item::Grenade: return _("Grenade");
        case Item::Jetpack: return _("Jetpack");
        default:            return "";
    }
}

const char* ItemTexturePath(Item item)
{
    return ITEM_INFO[static_cast<int>(item)].texture;
}

bool ItemIsInfinite(Item item)
{
    return ITEM_INFO[static_cast<int>(item)].infinite;
}

int ItemPrice(Item item)
{
    switch (item)
    {
        case Item::Bazooka: return GameConfig::PRICE_BAZOOKA;
        case Item::Grenade: return GameConfig::PRICE_GRENADE;
        case Item::Jetpack: return GameConfig::PRICE_JETPACK_REFILL;
        default:            return 0;
    }
}

bool Inventory::IsOpen() const
{
    return open;
}

void Inventory::Load()
{
    // La rueda se carga una sola vez; los iconos de las armas también.
    wheelTexture = ResourceManager::Get().GetTexture("assets/sprites/ui/inventory_wheel.png");
    if (wheelTexture.id != 0)
    {
        // La rueda se dibuja escalada: mipmaps y filtro suave para que no parpadee.
        GenTextureMipmaps(&wheelTexture);
        SetTextureFilter(wheelTexture, TEXTURE_FILTER_BILINEAR);
    }

    for (int i = 0; i < ITEM_COUNT; ++i)
    {
        const char* path = ItemTexturePath(static_cast<Item>(i));
        if (path == nullptr) continue;

        itemTextures[i] = ResourceManager::Get().GetTexture(path);
        if (itemTextures[i].id != 0)
        {
            // Mipmaps + filtro trilinear (assets/README.txt): se dibujan mucho
            // más pequeños que el PNG y así no salen dientes de sierra.
            GenTextureMipmaps(&itemTextures[i]);
            SetTextureFilter(itemTextures[i], TEXTURE_FILTER_TRILINEAR);
        }
    }
}

void Inventory::Reset()
{
    // Recursos iniciales: bazooka y granada limitadas, jetpack con depósito lleno.
    open = false;
    hovered = -1;

    for (int i = 0; i < 2; ++i)
    {
        bazookaAmmo[i] = 1;
        grenadeAmmo[i] = 2;
        jetpackFuel[i] = 100.0f;
    }
}

void Inventory::Open(const Player& player)
{
    open = true;
    hovered = static_cast<int>(player.GetSelectedItem());
}

void Inventory::Close()
{
    open = false;
    hovered = -1;
}

int Inventory::GetAmount(Item item, int team) const
{
    switch (item)
    {
        case Item::Bazooka: return bazookaAmmo[team];
        case Item::Grenade: return grenadeAmmo[team];
        case Item::Jetpack: return static_cast<int>(jetpackFuel[team]);
        default:            return -1;   // pistola, escopeta y franco son infinitas
    }
}

bool Inventory::IsAvailable(Item item, int team) const
{
    return ItemIsInfinite(item) || GetAmount(item, team) > 0;
}

bool Inventory::CanBuy(Item item, int team, const CreditWallet& wallet) const
{
    const int price = ItemPrice(item);
    return price > 0 && !IsAvailable(item, team) && wallet.CanAfford(team, price);
}

bool Inventory::TryBuy(Item item, int team, CreditWallet& wallet)
{
    if (!CanBuy(item, team, wallet)) return false;
    if (!wallet.TrySpend(team, ItemPrice(item))) return false;

    if (item == Item::Bazooka) ++bazookaAmmo[team];
    else if (item == Item::Grenade) ++grenadeAmmo[team];
    else if (item == Item::Jetpack) RefillJetpackFuel(team, GameConfig::JETPACK_REFILL_AMOUNT);
    return true;
}

void Inventory::Consume(Item item, int team)
{
    if (item == Item::Bazooka && bazookaAmmo[team] > 0)
    {
        --bazookaAmmo[team];
    }
    else if (item == Item::Grenade && grenadeAmmo[team] > 0)
    {
        --grenadeAmmo[team];
    }
}

float Inventory::GetJetpackFuel(int team) const
{
    return jetpackFuel[team];
}

void Inventory::ConsumeJetpackFuel(int team, float amount)
{
    jetpackFuel[team] -= amount;
    if (jetpackFuel[team] < 0.0f) jetpackFuel[team] = 0.0f;
}

void Inventory::RefillJetpackFuel(int team, float amount)
{
    if (amount <= 0.0f) return;
    const float previousFuel = jetpackFuel[team];
    jetpackFuel[team] += amount;
    if (jetpackFuel[team] > 100.0f) jetpackFuel[team] = 100.0f;
    if (jetpackFuel[team] > previousFuel)
        AudioManager::Get().PlaySfx("player/jetpack_refill.wav");
}

void Inventory::Replenish(int round)
{
    // Mínimo garantizado (issue #94): cada 5 rondas, un arma agotada vuelve
    // a tener una unidad, pero no se acumula. El resto de munición y las
    // recargas del jetpack se compran con créditos desde la rueda.
    if (round % 5 != 0) return;

    bool restored = false;
    for (int i = 0; i < 2; ++i)
    {
        if (bazookaAmmo[i] < 1) { bazookaAmmo[i] = 1; restored = true; }
        if (grenadeAmmo[i] < 1) { grenadeAmmo[i] = 1; restored = true; }
    }

    if (restored)
        AudioManager::Get().PlaySfx("inventory/replenish.wav", 0.8f);
}

void Inventory::Update(Player& player, CreditWallet& wallet)
{
    if (!open) return;

    // El equipo del jugador actual es el dueño del inventario.

    const int team = static_cast<int>(player.GetTeam());

    const Vector2 center = {
        static_cast<float>(GetScreenWidth()) * 0.5f,
        static_cast<float>(GetScreenHeight()) * 0.5f
    };
    const Vector2 mouse = GetMousePosition();
    const float dx = mouse.x - center.x;
    const float dy = mouse.y - center.y;
    const float distance = std::sqrt(dx * dx + dy * dy);

    // Mismos radios que usa Render() para que el ratón coincida con el dibujo.
    float size = static_cast<float>(GetScreenWidth());
    if (static_cast<float>(GetScreenHeight()) < size)
    {
        size = static_cast<float>(GetScreenHeight());
    }
    const float wheelSize = size * 0.68f;
    const float inner = wheelSize * (132.0f / 986.0f);

    if (distance < inner)
    {
        hovered = -1;
    }
    else
    {
        const float angle = std::atan2(dy, dx) * RAD2DEG;
        const float slice = 360.0f / static_cast<float>(ITEM_COUNT);
        const float start = -90.0f - slice * 0.5f;

        float normalized = angle - start;
        while (normalized < 0.0f) normalized += 360.0f;
        while (normalized >= 360.0f) normalized -= 360.0f;

        hovered = static_cast<int>(normalized / slice) % ITEM_COUNT;
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        Close();
        return;
    }

    // Clic en un sector: equipa y cierra. Si está agotado, antes intenta
    // comprar una unidad o una recarga del jetpack (tiene que ir antes de
    // comprobar IsAvailable).
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hovered >= 0)
    {
        const Item item = static_cast<Item>(hovered);

        // Si está agotado, intenta comprar una unidad.
        if (!IsAvailable(item, team))
        {
            if (TryBuy(item, team, wallet))
                AudioManager::Get().PlaySfx("inventory/buy.wav", 0.9f);
            else
                AudioManager::Get().PlaySfx("ui/back.wav", 0.8f);
        }

        if (IsAvailable(item, team))
        {
            if (player.GetSelectedItem() != item)
                AudioManager::Get().PlaySfx("inventory/equip.wav", 0.9f);
            player.SetSelectedItem(item);
        }
        Close();
        return;
    }

    // Soltar TAB/I: equipa el sector que esté bajo el ratón.
    if (!IsKeyDown(KEY_TAB) && !IsKeyDown(KEY_I))
    {
        if (hovered >= 0)
        {
            const Item item = static_cast<Item>(hovered);
            if (IsAvailable(item, team))
            {
                if (player.GetSelectedItem() != item)
                    AudioManager::Get().PlaySfx("inventory/equip.wav", 0.9f);
                player.SetSelectedItem(item);
            }
        }
        Close();
    }
}

void Inventory::Render(const Player& player, const CreditWallet& wallet) const
{
    if (!open) return;

    // La rueda se dibuja centrada y escala con la pantalla.

    const int team = static_cast<int>(player.GetTeam());
    const int selectedSlot = static_cast<int>(player.GetSelectedItem());

    const Vector2 center = {
        static_cast<float>(GetScreenWidth()) * 0.5f,
        static_cast<float>(GetScreenHeight()) * 0.5f
    };

    float size = static_cast<float>(GetScreenWidth());
    if (static_cast<float>(GetScreenHeight()) < size)
    {
        size = static_cast<float>(GetScreenHeight());
    }
    const float wheelSize = size * 0.68f;
    const float outer = wheelSize * 0.5f;
    const float inner = wheelSize * (132.0f / 986.0f);
    const float slice = 360.0f / static_cast<float>(ITEM_COUNT);

    // Oscurece el juego para que la rueda destaque.
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.45f));

    if (wheelTexture.id != 0)
    {
        DrawTexturePro(
            wheelTexture,
            { 0.0f, 0.0f, static_cast<float>(wheelTexture.width), static_cast<float>(wheelTexture.height) },
            { center.x - wheelSize * 0.5f, center.y - wheelSize * 0.5f, wheelSize, wheelSize },
            { 0.0f, 0.0f },
            0.0f,
            WHITE
        );
    }

    // Resaltado del sector bajo el ratón.
    if (hovered >= 0)
    {
        const float start = -90.0f - slice * 0.5f + static_cast<float>(hovered) * slice;
        DrawRing(center, inner, outer, start, start + slice, 48, Fade(WHITE, 0.18f));
    }

    for (int i = 0; i < ITEM_COUNT; ++i)
    {
        const float start = -90.0f - slice * 0.5f + static_cast<float>(i) * slice;
        const float mid = (start + start + slice) * 0.5f * DEG2RAD;
        const float radius = (inner + outer) * 0.5f;
        const Vector2 pos = {
            center.x + std::cos(mid) * radius,
            center.y + std::sin(mid) * radius
        };

        const Item item = static_cast<Item>(i);
        // Un objeto agotado se ve disponible si se puede comprar con un clic.
        const bool available = IsAvailable(item, team) || CanBuy(item, team, wallet);

        // Icono del objeto; si la textura no carga, su nombre como respaldo.
        const float maxSize = wheelSize * 0.26f;
        const Texture2D texture = itemTextures[i];

        if (texture.id != 0)
        {
            float scale = maxSize / static_cast<float>(texture.width);
            if (static_cast<float>(texture.height) * scale > maxSize)
            {
                scale = maxSize / static_cast<float>(texture.height);
            }

            const float width = static_cast<float>(texture.width) * scale;
            const float height = static_cast<float>(texture.height) * scale;
            DrawTexturePro(
                texture,
                { 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) },
                { pos.x - width * 0.5f, pos.y - height * 0.5f, width, height },
                { 0.0f, 0.0f },
                0.0f,
                available ? WHITE : Fade(WHITE, 0.3f)
            );
        }
        else
        {
            const char* label = ItemName(item);
            const int labelSize = static_cast<int>(maxSize * 0.20f);
            DrawText(
                label,
                static_cast<int>(pos.x - MeasureText(label, labelSize) * 0.5f),
                static_cast<int>(pos.y - labelSize * 0.5f),
                labelSize,
                available ? WHITE : GRAY
            );
        }

        // Marca del objeto equipado.
        if (i == selectedSlot)
        {
            DrawCircleLinesV(pos, maxSize * 0.52f, WHITE);
        }

        // Contador solo para objetos limitados; los infinitos no muestran nada.
        const int amountSize = static_cast<int>(maxSize * 0.16f);
        const float countOffset = maxSize * 0.48f + 6.0f;

        if (!ItemIsInfinite(item))
        {
            const char* amount = TextFormat("%d", GetAmount(item, team));
            const int x = static_cast<int>(pos.x - MeasureText(amount, amountSize) * 0.5f);
            const int y = static_cast<int>(pos.y + countOffset);

            DrawText(amount, x + 2, y + 2, amountSize, Fade(BLACK, 0.6f));
            DrawText(amount, x, y, amountSize, available ? WHITE : GRAY);

            // Precio de los objetos comprables: dorado si hay saldo, gris si no.
            const int price = ItemPrice(item);
            if (price > 0)
            {
                const int priceSize = static_cast<int>(static_cast<float>(amountSize) * 0.8f);
                const char* priceText = TextFormat(_("%d cr"), price);
                const int px = static_cast<int>(pos.x - MeasureText(priceText, priceSize) * 0.5f);
                const int py = y + amountSize + 2;
                const Color priceColor = wallet.CanAfford(team, price) ? GOLD : GRAY;

                DrawText(priceText, px + 2, py + 2, priceSize, Fade(BLACK, 0.6f));
                DrawText(priceText, px, py, priceSize, priceColor);
            }
        }
    }

    // Nombre del objeto bajo el ratón (o del equipado si no hay ninguno).
    Item shown = player.GetSelectedItem();
    if (hovered >= 0) shown = static_cast<Item>(hovered);

    // Un objeto agotado bajo el ratón indica si se compra con el clic.
    const char* name = ItemName(shown);
    if (hovered >= 0 && ItemPrice(shown) > 0 && !IsAvailable(shown, team))
    {
        if (CanBuy(shown, team, wallet))
        {
            name = shown == Item::Jetpack
                ? TextFormat(_("Refill %s (%d cr)"), ItemName(shown), ItemPrice(shown))
                : TextFormat(_("Buy %s (%d cr)"), ItemName(shown), ItemPrice(shown));
        }
        else
        {
            name = TextFormat(_("%s: no credits"), ItemName(shown));
        }
    }
    DrawText(
        name,
        static_cast<int>(center.x - MeasureText(name, 20) * 0.5f),
        static_cast<int>(center.y - 10.0f),
        20,
        WHITE
    );
}
