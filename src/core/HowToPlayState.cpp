#include <HowToPlayState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <AudioManager.hpp>
#include <raylib.h>
#include <I18N.hpp>

void HowToPlayState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
    {
        AudioManager::Get().PlaySfx("ui/back.wav");
        state_machine->remove_state(false);
    }
}

void HowToPlayState::update(float deltaTime)
{
    (void)deltaTime;
}

void HowToPlayState::render()
{
    BeginDrawing();

        DrawMenuBackground();

        const int width  = GetScreenWidth();
        const int height = GetScreenHeight();

        const char* title = _("How to play");
        DrawText(title, (width - MeasureText(title, 52)) / 2, height / 6, 52,
                 Color{ 46, 19, 5, 255 });

        const char* lines[] = {
            _("A / D or arrows: move"),
            _("W or up arrow: jump"),
            _("Mouse: aim"),
            _("Left click: shoot"),
            _("ENTER: end turn"),
            _("E: structures menu (1/2/3 or click to choose)"),
            _("Building: click to place | R flip | right click cancel"),
            _("ESC in game: back to menu")
        };

        int y = height / 2 - 130;
        for (const char* line : lines)
        {
            DrawText(line, (width - MeasureText(line, 26)) / 2, y, 26,
                     Color{ 46, 19, 5, 255 });
            y += 48;
        }

        const char* back = _("ESC or ENTER: back");
        DrawText(back, (width - MeasureText(back, 22)) / 2, height - 90, 22,
                 Color{ 90, 60, 36, 255 });

    EndDrawing();
}