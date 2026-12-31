#pragma once

#include <I18N.hpp>

// Accesorios de cabeza del jugador (assets/sprites/accessories/).
enum class Accessory
{
    None,
    CascoMilitar,
    CascoVikingo,
    Chistera,
    Corona,
    Gorra,
    GorroLana,
    SombreroVaquero,
    Count
};

// Nombre que se muestra en la pantalla de selección.
// Nombre que se muestra en la pantalla de selección.
inline const char* GetAccessoryName(Accessory accessory)
{
    switch (accessory)
    {
        case Accessory::CascoMilitar:    return _("Military helmet");
        case Accessory::CascoVikingo:    return _("Viking helmet");
        case Accessory::Chistera:        return _("Top hat");
        case Accessory::Corona:          return _("Crown");
        case Accessory::Gorra:           return _("Cap");
        case Accessory::GorroLana:       return _("Wool beanie");
        case Accessory::SombreroVaquero: return _("Cowboy hat");
        default:                         return _("None");
    }
}

// Accesorio elegido por cada equipo (lo llevan todos sus jugadores).
struct TeamAccessories
{
    Accessory left = Accessory::None;
    Accessory right = Accessory::None;
};

// Ruta del sprite del accesorio, o nullptr si no lleva ninguno.
inline const char* GetAccessoryFile(Accessory accessory)
{
    switch (accessory)
    {
        case Accessory::CascoMilitar:    return "assets/sprites/accessories/casco_militar.png";
        case Accessory::CascoVikingo:    return "assets/sprites/accessories/casco_vikingo.png";
        case Accessory::Chistera:        return "assets/sprites/accessories/chistera.png";
        case Accessory::Corona:          return "assets/sprites/accessories/corona.png";
        case Accessory::Gorra:           return "assets/sprites/accessories/gorra.png";
        case Accessory::GorroLana:       return "assets/sprites/accessories/gorro_lana.png";
        case Accessory::SombreroVaquero: return "assets/sprites/accessories/sombrero_vaquero.png";
        default:                         return nullptr;
    }
}
