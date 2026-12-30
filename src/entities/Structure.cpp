#include "Structure.hpp"
#include <AudioManager.hpp>
#include <GameTypes.hpp>
#include <ResourceManager.hpp>
#include <cmath>
#include <I18N.hpp>

namespace
{
    struct StructureInfo
    {
        const char* file;
        Vector2 size;        // tamaño en el juego (unidades de pantalla)
        Rectangle source;    // parte visible del PNG (sin el margen transparente)
    };

    // Proporciones sacadas de la parte visible de cada PNG de assets/sprites/structures/.
    const StructureInfo INFOS[] = {
        { "assets/sprites/structures/suelo_largo.png", { 120.0f, 35.0f },
          { 42.0f, 40.0f, 717.0f, 208.0f } },
        { "assets/sprites/structures/pared.png",       {  36.0f, 60.0f },
          { 39.0f, 38.0f, 433.0f, 724.0f } },
        { "assets/sprites/structures/escalera.png",    {  90.0f, 63.0f },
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
    switch (type)
    {
        case StructureType::Floor:  return _("Ground");
        case StructureType::Wall:   return _("Wall");
        case StructureType::Stairs: return _("Stairs");
    }
    return "";
}

Rectangle Structure::GetBoundsAt(StructureType type, Vector2 center)
{
    const Vector2 size = GetSize(type);
    return { center.x - size.x * 0.5f, center.y - size.y * 0.5f, size.x, size.y };
}

float Structure::GetSurfaceYAt(float x) const
{
    const Rectangle bounds = GetBounds();
    if (type != StructureType::Stairs) return bounds.y;

    float t = (x - bounds.x) / bounds.width;   // 0 en el borde izquierdo, 1 en el derecho
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    // Sin espejo la parte alta de la escalera está a la izquierda (como el PNG).
    if (flipped) t = 1.0f - t;
    return bounds.y + t * bounds.height;
}

float Structure::GetTopYOver(float minX, float maxX) const
{
    // La superficie es una recta: el punto más alto está en uno de los extremos.
    const float a = GetSurfaceYAt(minX);
    const float b = GetSurfaceYAt(maxX);
    return (a < b) ? a : b;
}

bool Structure::CollidesWith(Rectangle rect) const
{
    if (!CheckCollisionRecs(rect, GetBounds())) return false;

    // Por debajo de la superficie todo es sólido hasta la base.
    return rect.y + rect.height > GetTopYOver(rect.x, rect.x + rect.width);
}

float Structure::DistanceTo(Vector2 point) const
{
    const Rectangle bounds = GetBounds();

    // Punto del rectángulo más cercano al punto dado.
    float closestX = point.x;
    if (closestX < bounds.x) closestX = bounds.x;
    if (closestX > bounds.x + bounds.width) closestX = bounds.x + bounds.width;

    float closestY = point.y;
    if (closestY < bounds.y) closestY = bounds.y;
    if (closestY > bounds.y + bounds.height) closestY = bounds.y + bounds.height;

    const float dx = point.x - closestX;
    const float dy = point.y - closestY;
    return std::sqrt(dx * dx + dy * dy);
}

Color Structure::GetDamageTint() const
{
    const float ratio = hp / GameConfig::STRUCTURE_MAX_HP;
    const unsigned char value = static_cast<unsigned char>(130.0f + 125.0f * ratio);
    return { value, value, value, 255 };
}

void Structure::ApplyDamage(float amount)
{
    const float previousHp = hp;
    hp -= amount;
    if (hp < 0.0f) hp = 0.0f;
    if (hp < previousHp)
        AudioManager::Get().PlaySfx(IsDestroyed() ? "build/destroy.wav" : "build/damage.wav");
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
