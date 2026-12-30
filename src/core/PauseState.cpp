#include <PauseState.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <MainGameState.hpp>
#include <StateMachine.hpp>
#include <AudioManager.hpp>
#include <raylib.h>
#include <I18N.hpp>

PauseState::PauseState(MainGameState& gameState)
    : game(gameState)
{
    layout.Update();

    const char* options[OPTION_COUNT] = {
        _("Continue"),
        _("Restart game"),
        _("Leave game"),
        _("Quit game")
    };

    for (int i = 0; i < OPTION_COUNT; ++i)
        buttons[i] = MenuButton(options[i], { 415, 200 + i * 92.0f, 450, 72 });
}

void PauseState::init()
{
    AudioManager::Get().StopAllLoops();
    AudioManager::Get().PlayMusic("music/pause.ogg");
    AudioManager::Get().PlaySfx("ui/open_menu.wav");
}

void PauseState::handleInput()
{
    AudioManager& audio = AudioManager::Get();

    // Confirmacion: S = si, N o ESC = no.
    if (confirm != Confirm::None)
    {
        if (IsKeyPressed(KEY_S))
        {
            const Confirm action = confirm;
            confirm = Confirm::None;

            if (action == Confirm::Abandon)
            {
                audio.PlaySfx("ui/confirm.wav");
                game.RequestAbandon();
                state_machine->remove_state(false);
            }
            else if (action == Confirm::Quit)
            {
                state_machine->remove_state(true);
            }

            return;
        }

        if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE))
        {
            audio.PlaySfx("ui/back.wav");
            confirm = Confirm::None;
        }

        return;
    }

    // ESC tambien reanuda.
    if (IsKeyPressed(KEY_ESCAPE))
    {
        audio.PlaySfx("ui/back.wav");
        state_machine->remove_state(false);
        return;
    }

    const int previousSelected = selected;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        selected = (selected + 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        selected = (selected + OPTION_COUNT - 1) % OPTION_COUNT;
    if (selected != previousSelected)
        audio.PlaySfx("ui/hover.wav");

    layout.Update();
    const bool activate = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE);
    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        if (!buttons[i].Update(layout, i == selected, activate && i == selected)) continue;
        selected = i;
        // Abandonar y cerrar piden confirmacion antes.
        audio.PlaySfx(selected < 2 ? "ui/confirm.wav" : "ui/confirm_dialog.wav");
        switch (selected)
        {
            case 0:
                state_machine->remove_state(false);
                break;

            case 1:
                game.RequestRestart();
                state_machine->remove_state(false);
                break;

            case 2:
                confirm = Confirm::Abandon;
                break;

            case 3:
                confirm = Confirm::Quit;
                break;

            default:
                break;
        }
        return;
    }
}

void PauseState::update(float deltaTime)
{
    (void)deltaTime;
}

void PauseState::render()
{
    layout.Update();
    const Font font = ResourceManager::Get().GetFont("assets/fonts/LilitaOne-Regular.ttf", 128);
    auto centered = [&](const char* text, float y, float size) {
        const float height = layout.ScaleValue(size);
        Vector2 pos = layout.Point(640, y);
        pos.x -= MeasureTextEx(font, text, height, 0).x * 0.5f;
        DrawTextEx(font, text, pos, height, 0, RAYWHITE);
    };

    BeginDrawing();
    DrawMenuBackground();
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.48f));
    centered(_("PAUSE"), 85, 68);

    if (confirm != Confirm::None)
    {
        if (confirm == Confirm::Abandon)
            centered(_("The rival team will win the match."), 300, 34);
        else
            centered(_("Quit the game?"), 300, 34);

        centered(_("Confirm: S     Cancel: N / Esc"), 375, 24);
    }
    else
    {
        for (const MenuButton& button : buttons)
            button.Draw(layout, font);
        centered(_("Esc  Continue"), 610, 22);
    }
    EndDrawing();
}
