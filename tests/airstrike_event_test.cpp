#include <AirstrikeEvent.hpp>
#include <MainGameState.hpp>
#include <cassert>
#include <iostream>
int main() {
    AirstrikeEvent normal, custom(2, 2), invalid(0, 0);
    assert(!normal.ShouldStart(20) && normal.ShouldStart(21) && normal.ShouldStart(24));
    assert(!custom.ShouldStart(1) && custom.ShouldStart(2) && !custom.ShouldStart(3) && custom.ShouldStart(4));
    assert(invalid.ShouldStart(1));
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000, 700, "airstrike test");
    {
        MainGameState game;
        game.init();
        custom.Start(game, 1);
        assert(!custom.IsActive());
        custom.Start(game, 2);
        assert(custom.IsActive());
        custom.Update(game, 1.0f);
        assert(custom.IsActive());
        int frames = 0;
        while (custom.IsActive() && frames < 600) {
            custom.Update(game, 1.0f / 60);
            BeginDrawing(); ClearBackground(SKYBLUE); custom.Render(); EndDrawing();
            ++frames;
        }
        assert(!custom.IsActive());
        assert(game.AirstrikeHitsWater({500, 700}));
        game.unloadResources();
        std::cout << "PASS: configurable airstrike, warning and completion; " << frames << " frames\n";
    }
    CloseWindow();
}
