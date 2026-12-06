#pragma once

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
inline const char* GetAccessoryName(Accessory accessory)
{
    switch (accessory)
    {
        case Accessory::CascoMilitar:    return "Casco militar";
        case Accessory::CascoVikingo:    return "Casco vikingo";
        case Accessory::Chistera:        return "Chistera";
        case Accessory::Corona:          return "Corona";
        case Accessory::Gorra:           return "Gorra";
        case Accessory::GorroLana:       return "Gorro de lana";
        case Accessory::SombreroVaquero: return "Sombrero vaquero";
        default:                         return "Ninguno";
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
