#include <StateMachine.hpp>
#include <MainMenuState.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <Settings.hpp>
#include <memory>
#include <I18N.hpp>

extern "C" {
    #include <raylib.h>
}

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Draw your guns!");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    InitAudioDevice();
    I18N::Init();
    Settings::Load();
    AudioManager::Get().Preload();

    float delta_time = 0.0f;

    {
        StateMachine state_machine;

        state_machine.add_state(std::make_unique<MainMenuState>(), false);

        state_machine.handle_state_changes(delta_time);

        while (!WindowShouldClose() &&
               !state_machine.is_game_ending())
        {
            delta_time = GetFrameTime();

            state_machine.handle_state_changes(delta_time);
            state_machine.getCurrentState()->handleInput();
            state_machine.getCurrentState()->update(delta_time);
            state_machine.getCurrentState()->render();
            AudioManager::Get().Update(GetFrameTime());
        }

    } // StateMachine y sus estados se destruyen aquí.

    AudioManager::Get().UnloadAll();
    CloseAudioDevice();
    ResourceManager::Get().UnloadAll();
    CloseWindow();

    return 0;
}