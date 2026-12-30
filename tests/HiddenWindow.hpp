#pragma once

#include <raylib.h>

// Ventana oculta de raylib para los tests que necesitan OpenGL (texturas).
// Se usa como fixture global: se abre una sola vez, antes del primer caso, y se
// cierra después del último, porque abrirla en cada caso sería lento.
//
//   BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);
struct HiddenWindow {
    static constexpr int WIDTH = 1000;
    static constexpr int HEIGHT = 700;

    HiddenWindow() {
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(WIDTH, HEIGHT, "Draw your guns! (tests)");
    }

    ~HiddenWindow() { CloseWindow(); }
};
