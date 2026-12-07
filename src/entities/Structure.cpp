#include "Structure.hpp"
#include <GameTypes.hpp>
#include <ResourceManager.hpp>

namespace
{
    struct StructureInfo
    {
        const char* name;
        const char* file;
        Vector2 size;        // tamaño en el juego (unidades de pantalla)
        Rectangle source;    // parte visible del PNG (sin el margen transparente)
    };

    // Proporciones sacadas de la parte visible de cada PNG de assets/sprites/structures/.
    const StructureInfo INFOS[] = {
        { "Suelo",    "assets/sprites/structures/suelo_largo.png", { 120.0f, 35.0f },
          { 42.0f, 40.0f, 717.0f, 208.0f } },
        { "Pared",    "assets/sprites/structures/pared.png",       {  36.0f, 60.0f },
          { 39.0f, 38.0f, 433.0f, 724.0f } },
        { "Escalera", "assets/sprites/structures/escalera.png",    {  90.0f, 63.0f },
          { 42.0f, 41.0f, 684.0f, 478.0f } },
    };

    const StructureInfo& Info(StructureType type)
    {
        return INFOS[static_cast<int>(type)];
    }
}

Structure::Structure(StructureType type, Vector2 center, bool flipped)
    : type(type),
      center(center),
      flipped(flipped),
      hp(GameConfig::STRUCTURE_MAX_HP)
{
}

Vector2 Structure::GetSize(StructureType type)
{
    return Info(type).size;
}

const char* Structure::GetTexturePath(StructureType type)
{
    return Info(type).file;
}

const char* Structure::GetName(StructureType type)
{
    return Info(type).name;
}

Rectangle Structure::GetBoundsAt(StructureType type, Vector2 center)
{
    const Vector2 size = GetSize(type);
    return { center.x - size.x * 0.5f, center.y - size.y * 0.5f, size.x, size.y };
}

void Structure::ApplyDamage(float amount)
{
    hp -= amount;
    if (hp < 0.0f) hp = 0.0f;
}

void Structure::Render(Color tint) const
{
    RenderInto(GetBounds(), tint);
}

void Structure::RenderScaled(float scale, Color tint) const
{
    const Vector2 size = GetSize(type);
    const Vector2 scaled = { size.x * scale, size.y * scale };
    RenderInto({ center.x - scaled.x * 0.5f, center.y - scaled.y * 0.5f, scaled.x, scaled.y }, tint);
}

void Structure::RenderInto(Rectangle destination, Color tint) const
{
    const StructureInfo& info = Info(type);
    const Texture2D texture = ResourceManager::Get().GetTexture(info.file);

    if (texture.id == 0)
    {
        DrawRectangleRec(destination, ColorTint(BROWN, tint));
        return;
    }

    // Un ancho negativo en el origen hace el espejo horizontal en raylib.
    Rectangle source = info.source;
    if (flipped) source.width = -source.width;

    DrawTexturePro(texture, source, destination, { 0.0f, 0.0f }, 0.0f, tint);
}
