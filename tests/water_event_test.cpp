#include "Map.hpp"
#include "WaterRiseEvent.hpp"
#include "ResourceManager.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
int main() {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(800,600,"water test");
    {
        Map map(800,600);
        map.generateTerrain();
        WaterRiseEvent event;
        assert(!event.ShouldStart(16));
        assert(event.ShouldStart(17));
        assert(map.getWaterRiseForRound(17) > 0);
        assert(map.getWaterRiseForRound(18) == 2*map.getWaterRiseForRound(17));
        int initial = map.getWaterTopY();
        auto start = std::chrono::steady_clock::now();
        for(int i=0;i<600;++i) {
            map.raiseWater(0.1f);
            BeginDrawing(); ClearBackground(SKYBLUE); map.draw(); EndDrawing();
        }
        auto end = std::chrono::steady_clock::now();
        assert(map.getWaterTopY() < initial);
        std::cout << "600 frames: " << std::chrono::duration<double,std::milli>(end-start).count()/600 << " ms/frame\n";
        map.raiseWater(10000);
        assert(map.getWaterTopY()==0);
        map.generateTerrain();
        assert(map.getWaterTopY()==initial);
    }
    ResourceManager::Get().UnloadAll(); CloseWindow();
}
