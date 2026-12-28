#pragma once
#include <raylib.h>
#include <string>
#include <utility>

class UILayout;

class MenuButton
{
public:
    MenuButton() = default;
    MenuButton(std::string text, Rectangle designBounds);

    // Devuelve true el frame en el que se pulsa (raton o teclado). Suena al
    // entrar el raton; el resto de sonidos los pone cada estado.
    bool Update(const UILayout& layout, bool focused, bool activated);
    void Draw(const UILayout& layout, const Font& font) const;
    void SetLabel(std::string text) { label = std::move(text); }

    Rectangle GetScreenBounds(const UILayout& layout) const;

private:
    std::string label;
    Rectangle bounds = { 0, 0, 0, 0 };   // coordenadas de diseno
    bool focused = false;
    bool hovered = false;
    bool updated = false;   // evita que suene si el raton ya estaba encima al abrir
};
