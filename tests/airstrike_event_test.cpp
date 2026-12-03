#include <AirstrikeEvent.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <cassert>
#include <chrono>
#include <iostream>
int main() {
    InitWindow(800, 600, "Airstrike test");
    {
        MainGameState game;
        game.init();
        AirstrikeEvent event;
        for (int r=1; r<=30; ++r) assert(event.ShouldStart(r)==(r>=20 && r%3==0));
        MapEventManager disabled;
        disabled.Add(std::make_unique<AirstrikeEvent>());
        disabled.BeginRound(game,21);
        assert(!disabled.IsActive());
        MapEventManager enabled({false,false,true});
        enabled.Add(std::make_unique<AirstrikeEvent>());
        enabled.BeginRound(game,20);
        assert(!enabled.IsActive());
        enabled.BeginRound(game,21);
        assert(enabled.IsActive());
        assert(ResourceManager::Get().GetTexture("assets/sprites/events/misil.png").id != 0);
        double worst=0, total=0;
        for (int i=0;i<240;++i) {
            auto start=std::chrono::steady_clock::now();
            enabled.Update(game,1.f/60);
            double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            worst=std::max(worst,ms); total+=ms;
            if(i<89) assert(enabled.IsActive());
            BeginDrawing(); ClearBackground(SKYBLUE); enabled.Render(); EndDrawing();
        }
        assert(!enabled.IsActive());
        enabled.BeginRound(game,21); assert(!enabled.IsActive());
        enabled.BeginRound(game,24); assert(enabled.IsActive());
        enabled.Update(game,10); assert(!enabled.IsActive());
        std::cout << "PASS; 240 frames; mean update " << total/240 << " ms; max " << worst << " ms\n";
    }
    ResourceManager::Get().UnloadAll(); CloseWindow();
}
