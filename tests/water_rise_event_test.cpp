#include <WaterRiseEvent.hpp>
#include <MainGameState.hpp>
#include <Map.hpp>
#include <cassert>
#include <cmath>
#include <iostream>
int main() {
    WaterRiseEvent normal, custom(3), invalid(0);
    assert(!normal.ShouldStart(16) && normal.ShouldStart(17));
    assert(!custom.ShouldStart(2) && custom.ShouldStart(3) && custom.ShouldStart(4));
    assert(invalid.ShouldStart(1));
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1000, 700, "water test");
    {
        Map map(1000, 700);
        int initial = map.getWaterTopY();
        assert(map.waterRiseForRound(2, 3) == 0);
        assert(std::abs(map.waterRiseForRound(4, 3) - 3.5f) < 0.001f);
        map.raiseWater(10);
        assert(map.getWaterTopY() == initial - 10);
        map.raiseWater(10000);
        assert(map.getWaterTopY() == 0);
        MainGameState game;
        game.init();
        custom.Start(game, 2);
        assert(!custom.IsActive());
        custom.Start(game, 3);
        assert(custom.IsActive());
        custom.Update(game, 0.01f);
        assert(custom.IsActive());
        custom.Update(game, 1.0f);
        assert(!custom.IsActive());
        game.unloadResources();
    }
    CloseWindow();
    std::cout << "PASS: configurable water rise, progressive update and bounds\n";
}
