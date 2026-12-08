#include <UfoEvent.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <cassert>
#include <chrono>
#include <iostream>
int main(){ UfoEvent standard, custom(2), invalid(0); assert(standard.ShouldStart(6)&&!standard.ShouldStart(5)); assert(custom.ShouldStart(2)&&!custom.ShouldStart(6)); assert(invalid.ShouldStart(1)); SetConfigFlags(FLAG_WINDOW_HIDDEN); InitWindow(1000,700,"test"); { MainGameState game; game.init(); custom.Start(game,1); assert(!custom.IsActive()); custom.Start(game,2); assert(custom.IsActive()); auto start=std::chrono::steady_clock::now(); for(int i=0;i<301;++i){custom.Update(game,1.f/60); BeginDrawing(); custom.Render(); EndDrawing();} assert(!custom.IsActive()); std::cout<<"PASS 301 frames, mean ms "<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/301<<std::endl; game.unloadResources(); } CloseWindow(); }
