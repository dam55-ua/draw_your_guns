#pragma once
#include <raylib.h>
#include <optional>
#include <Structure.hpp>

// Menú emergente del turno para elegir qué estructura colocar (issue #74).
// Se elige con clic sobre una opción o con las teclas 1, 2 y 3.
class StructureMenu
{
    public:
        void Open() { open = true; }
        void Close() { open = false; }
        bool IsOpen() const { return open; }

        // Devuelve el tipo elegido el frame en el que se elige (y cierra el menú).
        // Un clic fuera del panel lo cierra sin elegir nada.
        std::optional<StructureType> Update();
        void Render() const;

    private:
        Rectangle GetPanelBounds() const;
        Rectangle GetOptionBounds(int index) const;
        int GetHoveredOption() const;

        bool open = false;
};
