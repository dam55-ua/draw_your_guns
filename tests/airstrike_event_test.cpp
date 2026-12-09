#include <AirstrikeEvent.hpp>
#include <MainGameState.hpp>
#include <cassert>
#include <iostream>
int main() {
    AirstrikeEvent normal, custom(2, 2), invalid(0, 0), everyRound(1, 1);
    assert(!normal.ShouldStart(19) && normal.ShouldStart(20) && !normal.ShouldStart(21));
    assert(normal.ShouldStart(23) && normal.ShouldStart(26) && !normal.ShouldStart(24));
    for (int r = 1; r <= 10; ++r) assert(everyRound.ShouldStart(r));
    assert(!custom.ShouldStart(1) && custom.ShouldStart(2) && !custom.ShouldStart(3) && custom.ShouldStart(4));
    assert(invalid.ShouldStart(1) && invalid.ShouldStart(2));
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
