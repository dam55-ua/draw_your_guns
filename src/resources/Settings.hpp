#pragma once

// Configuración del jugador (volúmenes, silencio y pantalla completa). Se
// guarda en un archivo de texto en la carpeta del usuario:
//   Windows: %APPDATA%/draw_your_guns/settings.cfg
//   Linux:   $XDG_CONFIG_HOME o ~/.config, en draw_your_guns/settings.cfg
// Si no se encuentra esa carpeta, junto al ejecutable.
namespace Settings
{
    // Lee el archivo y lo aplica. Lo que falte o no sea válido se queda con su
    // valor por defecto. Llamar tras InitWindow() e InitAudioDevice().
    void Load();

    // Guarda los valores que hay ahora mismo en el juego.
    void Save();
}
