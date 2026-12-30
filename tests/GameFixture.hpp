#pragma once

#include "HiddenWindow.hpp"
#include <MainGameState.hpp>
#include <MapEvent.hpp>

// Partida nueva para cada caso. Necesita la ventana abierta: el test tiene que
// registrar también HiddenWindow como fixture global.
struct GameFixture {
    static constexpr float DT = 1.0f / 60.0f;

    MainGameState game;

    GameFixture() { game.init(); }
    ~GameFixture() { game.unloadResources(); }

    // Avanza y dibuja un fotograma del evento, como en el juego.
    void PlayFrame(MapEvent& event) {
        event.Update(game, DT);
        BeginDrawing();
        ClearBackground(SKYBLUE);
        event.Render();
        EndDrawing();
    }
};
