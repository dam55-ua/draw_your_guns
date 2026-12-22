#include <SettingsState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <raylib.h>

namespace
{
    // Coordenadas del lienzo de diseño (1280x720).
    const float CENTER_X = 640.0f;
    const float TITLE_Y = 40.0f;
    const float BUTTON_WIDTH = 640.0f;
    const float BUTTON_HEIGHT = 76.0f;
    const float FIRST_BUTTON_Y = 140.0f;
    const float BUTTON_STEP = 92.0f;
    const float HINT_Y = 630.0f;

    const Color TEXT_DARK = { 46, 19, 5, 255 };

    const char* YesNo(bool value) { return value ? "SI" : "NO"; }
}

SettingsState::SettingsState()
{
    for (int i = 0; i < OPTION_COUNT; ++i)
        buttons[i] = MenuButton("", { CENTER_X - BUTTON_WIDTH * 0.5f, FIRST_BUTTON_Y + i * BUTTON_STEP,
                                      BUTTON_WIDTH, BUTTON_HEIGHT });
}

void SettingsState::init()
{
    font = ResourceManager::Get().GetFont("assets/fonts/LilitaOne-Regular.ttf", 128);
    layout.Update();
}

void SettingsState::ChangeOption(int option)
{
    if (option == FULLSCREEN)
    {
        ToggleFullscreen();
        AudioManager::Get().PlaySfx("ui/toggle.wav");
    }
}

void SettingsState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        AudioManager::Get().PlaySfx("ui/back.wav");
        state_machine->remove_state(false);
        return;
    }

    const int previousFocus = focus;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) focus = (focus + 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   focus = (focus + OPTION_COUNT - 1) % OPTION_COUNT;
    if (focus != previousFocus) AudioManager::Get().PlaySfx("ui/hover.wav");

    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT) ||
        IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
        ChangeOption(focus);
}

void SettingsState::update(float deltaTime)
{
    (void)deltaTime;
    layout.Update();

    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        if (buttons[i].Update(layout, focus == i, false))
        {
            focus = i;
            ChangeOption(i);
        }
    }
}

void SettingsState::RefreshLabels()
{
    buttons[FULLSCREEN].SetLabel(TextFormat("Pantalla completa: %s", YesNo(IsWindowFullscreen())));
}

void SettingsState::DrawCenteredText(const char* text, float y, float size) const
{
    const float scaledSize = layout.ScaleValue(size);
    const float spacing = layout.ScaleValue(1.0f);
    const Vector2 textSize = MeasureTextEx(font, text, scaledSize, spacing);
    const Vector2 position = layout.Point(CENTER_X, y);
    DrawTextEx(font, text, { position.x - textSize.x * 0.5f, position.y }, scaledSize, spacing, TEXT_DARK);
}

void SettingsState::render()
{
    RefreshLabels();

    BeginDrawing();

        DrawMenuBackground();
        DrawCenteredText("CONFIGURACIÓN", TITLE_Y, 60.0f);

        for (const MenuButton& button : buttons)
            button.Draw(layout, font);

        DrawCenteredText("Flechas, INTRO o ESPACIO: cambiar | ESC: volver", HINT_Y, 22.0f);

    EndDrawing();
}
