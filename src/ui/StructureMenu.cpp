#include "StructureMenu.hpp"
#include <ResourceManager.hpp>
#include <I18N.hpp>

namespace
{
    const int OPTION_COUNT = static_cast<int>(StructureType::Count);

    const float OPTION_WIDTH = 150.0f;
    const float OPTION_HEIGHT = 130.0f;
    const float OPTION_GAP = 16.0f;
    const float PANEL_PADDING = 16.0f;
    const float TITLE_HEIGHT = 34.0f;
    const float PANEL_BOTTOM_MARGIN = 90.0f;   // deja libre la ayuda de abajo

    // Mismos colores que MenuButton para que encaje con el resto de menús.
    const Color FILL       = { 245, 161, 28, 255 };
    const Color FILL_FOCUS = { 255, 188, 72, 255 };
    const Color BORDER     = {  46,  19,  5, 255 };
    const Color TEXT       = { 255, 244, 224, 255 };

    const int KEYS[] = { KEY_ONE, KEY_TWO, KEY_THREE };
}

Rectangle StructureMenu::GetPanelBounds() const
{
    const float width = PANEL_PADDING * 2.0f + OPTION_WIDTH * OPTION_COUNT
                      + OPTION_GAP * (OPTION_COUNT - 1);
    const float height = PANEL_PADDING * 2.0f + TITLE_HEIGHT + OPTION_HEIGHT;

    return { (static_cast<float>(GetScreenWidth()) - width) * 0.5f,
             static_cast<float>(GetScreenHeight()) - PANEL_BOTTOM_MARGIN - height,
             width, height };
}

Rectangle StructureMenu::GetOptionBounds(int index) const
{
    const Rectangle panel = GetPanelBounds();
    return { panel.x + PANEL_PADDING + index * (OPTION_WIDTH + OPTION_GAP),
             panel.y + PANEL_PADDING + TITLE_HEIGHT,
             OPTION_WIDTH, OPTION_HEIGHT };
}

int StructureMenu::GetHoveredOption() const
{
    const Vector2 mouse = GetMousePosition();
    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        if (CheckCollisionPointRec(mouse, GetOptionBounds(i))) return i;
    }
    return -1;
}

std::optional<StructureType> StructureMenu::Update()
{
    if (!open) return std::nullopt;

    int chosen = -1;

    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        if (IsKeyPressed(KEYS[i])) chosen = i;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        chosen = GetHoveredOption();
        if (chosen < 0 && !CheckCollisionPointRec(GetMousePosition(), GetPanelBounds()))
        {
            open = false;   // clic fuera: se cierra sin elegir
        }
    }

    if (chosen < 0) return std::nullopt;

    open = false;
    return static_cast<StructureType>(chosen);
}

void StructureMenu::Render() const
{
    if (!open) return;

    const Rectangle panel = GetPanelBounds();
    DrawRectangleRounded(panel, 0.12f, 8, Fade(BORDER, 0.9f));

    const char* title = _("Choose structure");
    const int titleSize = 24;
    DrawText(title,
             static_cast<int>(panel.x + (panel.width - MeasureText(title, titleSize)) * 0.5f),
             static_cast<int>(panel.y + PANEL_PADDING),
             titleSize, TEXT);

    const int hovered = GetHoveredOption();

    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        const StructureType type = static_cast<StructureType>(i);
        const Rectangle option = GetOptionBounds(i);

        DrawRectangleRounded(option, 0.2f, 8, (i == hovered) ? FILL_FOCUS : FILL);

        // Vista previa del sprite, escalada para caber en la opción.
        const Vector2 size = Structure::GetSize(type);
        const float maxW = option.width - 30.0f;
        const float maxH = option.height - 50.0f;
        float scale = maxW / size.x;
        if (size.y * scale > maxH) scale = maxH / size.y;

        const Vector2 previewCenter = { option.x + option.width * 0.5f,
                                        option.y + 12.0f + maxH * 0.5f };
        Structure preview(type, previewCenter);
        preview.RenderScaled(scale);

        const char* name = TextFormat("%d. %s", i + 1, Structure::GetName(type));
        const int nameSize = 20;
        DrawText(name,
                 static_cast<int>(option.x + (option.width - MeasureText(name, nameSize)) * 0.5f),
                 static_cast<int>(option.y + option.height - 30.0f),
                 nameSize, BORDER);
    }
}
