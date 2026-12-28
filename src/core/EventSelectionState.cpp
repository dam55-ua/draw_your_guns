#include <EventSelectionState.hpp>
#include <AccessorySelectionState.hpp>
#include <MainMenuState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <raylib.h>
#include <memory>

namespace
{
    // Coordenadas del lienzo de diseño (1280x720).
    const float CENTER_X = 640.0f;
    const float TITLE_Y = 40.0f;
    const float BUTTON_WIDTH = 760.0f;
    const float BUTTON_HEIGHT = 80.0f;
    const float BUTTON_X = CENTER_X - BUTTON_WIDTH * 0.5f;
    const float FIRST_BUTTON_Y = 150.0f;
    const float BUTTON_STEP = 104.0f;
    const float HINT_Y = 600.0f;
    const float HINT_STEP = 36.0f;

    const int MIN_ROUND = 1;
    const int MAX_ROUND = 999;

    const Color TEXT_DARK = { 46, 19, 5, 255 };

    const char* Check(bool enabled) { return enabled ? "X" : " "; }

    void Adjust(int& value, int step)
    {
        const int next = value + step;
        if (next < MIN_ROUND || next > MAX_ROUND) return;   // en el tope no suena

        value = next;
        AudioManager::Get().PlaySfx("ui/value_tick.wav");
    }
}

EventSelectionState::EventSelectionState(MapEventConfig config)
    : config(config)
{
    for (int i = 0; i < OPTION_COUNT; ++i)
        buttons[i] = MenuButton("", { BUTTON_X, FIRST_BUTTON_Y + i * BUTTON_STEP, BUTTON_WIDTH, BUTTON_HEIGHT });
    RefreshLabels();
}

void EventSelectionState::init()
{
    font = ResourceManager::Get().GetFont("assets/fonts/LilitaOne-Regular.ttf", 128);
    layout.Update();
}

void EventSelectionState::Activate(int option)
{
    AudioManager::Get().PlaySfx(option < 3 ? "ui/toggle.wav" : "ui/confirm.wav");

    switch (option) {
        case 0: config.ufo = !config.ufo; break;
        case 1: config.water = !config.water; break;
        case 2: config.airstrike = !config.airstrike; break;
        case 3: state_machine->add_state(std::make_unique<AccessorySelectionState>(config), true); break;
    }
}

void EventSelectionState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE)) {
        AudioManager::Get().PlaySfx("ui/back.wav");
        state_machine->add_state(std::make_unique<MainMenuState>(), true);
        return;
    }

    const int previousFocus = focus;
    if (IsKeyPressed(KEY_DOWN)) focus = (focus + 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_UP)) focus = (focus + OPTION_COUNT - 1) % OPTION_COUNT;
    if (focus != previousFocus) AudioManager::Get().PlaySfx("ui/hover.wav");

    const int step = IsKeyPressed(KEY_RIGHT) ? 1 : (IsKeyPressed(KEY_LEFT) ? -1 : 0);
    if (step != 0) {
        if (focus == 0) Adjust(config.ufoStartRound, step);
        if (focus == 1) Adjust(config.waterStartRound, step);
        if (focus == 2) Adjust(config.airstrikeStartRound, step);
    }
    if (focus == 2) {
        if (IsKeyPressed(KEY_Q)) Adjust(config.airstrikeInterval, -1);
        if (IsKeyPressed(KEY_E)) Adjust(config.airstrikeInterval, +1);
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) Activate(focus);
}

void EventSelectionState::update(float)
{
    layout.Update();

    for (int i = 0; i < OPTION_COUNT; ++i) {
        // Con el ratón: un clic selecciona la opción y la activa.
        if (buttons[i].Update(layout, focus == i, false)) {
            focus = i;
            Activate(i);
            return;   // "Seleccionar accesorios" puede haber cambiado de estado
        }
    }
}

void EventSelectionState::RefreshLabels()
{
    buttons[0].SetLabel(TextFormat("[%s] UFO Loco (ronda %d)", Check(config.ufo), config.ufoStartRound));
    buttons[1].SetLabel(TextFormat("[%s] Subida del mar (ronda %d+)", Check(config.water), config.waterStartRound));
    buttons[2].SetLabel(TextFormat("[%s] Ataque aereo (ronda %d+, cada %d)", Check(config.airstrike),
                                   config.airstrikeStartRound, config.airstrikeInterval));
    buttons[3].SetLabel("Seleccionar accesorios de jugadores");
}

void EventSelectionState::DrawCenteredText(const char* text, float centerX, float y, float size, Color color) const
{
    const float scaledSize = layout.ScaleValue(size);
    const float spacing = layout.ScaleValue(1.0f);
    const Vector2 textSize = MeasureTextEx(font, text, scaledSize, spacing);
    const Vector2 position = layout.Point(centerX, y);
    DrawTextEx(font, text, { position.x - textSize.x * 0.5f, position.y }, scaledSize, spacing, color);
}

void EventSelectionState::render()
{
    RefreshLabels();

    BeginDrawing();

        DrawMenuBackground();
        DrawCenteredText("EVENTOS DEL MAPA", CENTER_X, TITLE_Y, 60.0f, TEXT_DARK);

        for (const MenuButton& button : buttons)
            button.Draw(layout, font);

        DrawCenteredText("Flechas: seleccionar | ENTER: confirmar | ESC: volver",
                         CENTER_X, HINT_Y, 22.0f, TEXT_DARK);
        DrawCenteredText("Izquierda/derecha: ronda | Ataque aereo: Q/E intervalo",
                         CENTER_X, HINT_Y + HINT_STEP, 22.0f, TEXT_DARK);

    EndDrawing();
}
