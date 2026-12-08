#include <EventSelectionState.hpp>
#include <AccessorySelectionState.hpp>
#include <MainMenuState.hpp>
#include <StateMachine.hpp>

void EventSelectionState::handleInput() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        state_machine->add_state(std::make_unique<MainMenuState>(), true);
        return;
    }
    if (IsKeyPressed(KEY_DOWN)) focus = (focus + 1) % 4;
    if (IsKeyPressed(KEY_UP)) focus = (focus + 3) % 4;
    if (focus == 0) {
        if (IsKeyPressed(KEY_LEFT) && config.ufoStartRound > 1) --config.ufoStartRound;
        if (IsKeyPressed(KEY_RIGHT) && config.ufoStartRound < 999) ++config.ufoStartRound;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
        switch (focus) {
            case 0: config.ufo = !config.ufo; break;
            case 1: config.water = !config.water; break;
            case 2: config.airstrike = !config.airstrike; break;
            case 3: state_machine->add_state(std::make_unique<AccessorySelectionState>(config), true); break;
        }
    }
}
void EventSelectionState::render() {
    BeginDrawing();
    ClearBackground(SKYBLUE);
    DrawText("EVENTOS DEL MAPA", 40, 40, 36, DARKBLUE);
    const char* labels[] = {"UFO Loco", "Subida del mar", "Ataque aereo", "Empezar partida"};
    const bool enabled[] = {config.ufo, config.water, config.airstrike};
    for (int i = 0; i < 4; ++i) {
        const char* label = i < 3 ? TextFormat("[%s] %s", enabled[i] ? "X" : " ", labels[i]) : labels[i];
        if (i == 0) label = TextFormat("[%s] UFO Loco (ronda %d)", config.ufo ? "X" : " ", config.ufoStartRound);
        DrawText(label, 60, 110 + i * 55, 28, focus == i ? MAROON : DARKGRAY);
    }
    DrawText("Flechas: seleccionar | ENTER: confirmar | ESC: volver", 40, 350, 20, DARKGRAY);
    DrawText("UFO: izquierda/derecha para cambiar ronda", 40, 380, 20, DARKGRAY);
    EndDrawing();
}
