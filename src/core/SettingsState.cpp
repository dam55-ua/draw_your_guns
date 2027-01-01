#include <SettingsState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <Settings.hpp>
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <I18N.hpp>

namespace
{
    // Coordenadas del lienzo de diseño (1280x720).
    const float CENTER_X = 640.0f;
    const float TITLE_Y = 40.0f;
    const float BUTTON_WIDTH = 640.0f;
    const float BUTTON_HEIGHT = 68.0f;
    const float FIRST_BUTTON_Y = 125.0f;
    const float BUTTON_STEP = 78.0f;
    const float HINT_Y = 630.0f;

    const int VOLUME_STEP = 10;   // en %

    const Color TEXT_DARK = { 46, 19, 5, 255 };

    const char* YesNo(bool value) { return value ? _("Yes") : _("No"); }

    int Percent(float volume) { return static_cast<int>(std::lround(volume * 100.0f)); }
}

SettingsState::SettingsState()
{
    for (int i = 0; i < OPTION_COUNT; ++i)
        buttons[i] = MenuButton("", { CENTER_X - BUTTON_WIDTH * 0.5f, FIRST_BUTTON_Y + i * BUTTON_STEP,
                                      BUTTON_WIDTH, BUTTON_HEIGHT });
}

void SettingsState::init()
{
    font = ResourceManager::Get().GetFont("assets/fonts/LilitaOne-Regular.ttf", 128);
    layout.Update();
}

void SettingsState::ChangeOption(int option, int step)
{
    AudioManager& audio = AudioManager::Get();

    if (option == LANGUAGE)
    {
        int index = static_cast<int>(I18N_GetLanguagePreference());
        index = (index + step + 2) % 2;
        I18N_SetLanguagePreference(static_cast<LanguagePreference>(index));
        audio.PlaySfx("ui/value_tick.wav");
        return;
    }

    if (option == MUTED || option == FULLSCREEN)
    {
        if (option == MUTED) audio.SetMuted(!audio.IsMuted());
        else                 ToggleFullscreen();

        audio.PlaySfx("ui/toggle.wav");
        return;
    }

    float current = audio.GetMasterVolume();
    if (option == MUSIC_VOLUME) current = audio.GetMusicVolume();
    if (option == SFX_VOLUME)   current = audio.GetSfxVolume();

    const int percent = std::clamp(Percent(current) + step * VOLUME_STEP, 0, 100);
    if (percent == Percent(current)) return;   // en el tope no suena

    const float volume = percent / 100.0f;
    if (option == MASTER_VOLUME) audio.SetMasterVolume(volume);
    if (option == MUSIC_VOLUME)  audio.SetMusicVolume(volume);
    if (option == SFX_VOLUME)    audio.SetSfxVolume(volume);

    // Sirve de prueba: suena ya con el volumen nuevo. El de la música se nota
    // en la que está sonando.
    audio.PlaySfx("ui/value_tick.wav");
}

void SettingsState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        AudioManager::Get().PlaySfx("ui/back.wav");
        Settings::Save();
        state_machine->remove_state(false);
        return;
    }

    const int previousFocus = focus;
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) focus = (focus + 1) % OPTION_COUNT;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   focus = (focus + OPTION_COUNT - 1) % OPTION_COUNT;
    if (focus != previousFocus) AudioManager::Get().PlaySfx("ui/hover.wav");

    if (IsKeyPressed(KEY_LEFT))  ChangeOption(focus, -1);
    if (IsKeyPressed(KEY_RIGHT)) ChangeOption(focus, +1);

    const bool isToggle = (focus == MUTED || focus == FULLSCREEN || focus == LANGUAGE);
    if (isToggle && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))
        ChangeOption(focus, +1);
}

void SettingsState::update(float deltaTime)
{
    (void)deltaTime;
    layout.Update();

    for (int i = 0; i < OPTION_COUNT; ++i)
    {
        if (buttons[i].Update(layout, focus == i, false))
        {
            focus = i;
            // En los volúmenes, clic en la mitad izquierda baja y en la derecha sube.
            const bool leftHalf = GetMousePosition().x < layout.Point(CENTER_X, 0.0f).x;
            ChangeOption(i, leftHalf ? -1 : +1);
        }
    }
}

void SettingsState::RefreshLabels()
{
    const AudioManager& audio = AudioManager::Get();

    const char* languageName = (I18N_GetLanguagePreference() == LanguagePreference::Spanish)
        ? _("Spanish") : _("English");
    buttons[LANGUAGE].SetLabel(TextFormat(_("<   Language: %s   >"), languageName));
    buttons[MASTER_VOLUME].SetLabel(TextFormat(_("<   Master volume: %d %%   >"), Percent(audio.GetMasterVolume())));
    buttons[MUSIC_VOLUME].SetLabel(TextFormat(_("<   Music volume: %d %%   >"), Percent(audio.GetMusicVolume())));
    buttons[SFX_VOLUME].SetLabel(TextFormat(_("<   Effects volume: %d %%   >"), Percent(audio.GetSfxVolume())));
    buttons[MUTED].SetLabel(TextFormat(_("Mute all: %s"), YesNo(audio.IsMuted())));
    buttons[FULLSCREEN].SetLabel(TextFormat(_("Fullscreen: %s"), YesNo(IsWindowFullscreen())));
}

void SettingsState::DrawCenteredText(const char* text, float y, float size) const
{
    const float scaledSize = layout.ScaleValue(size);
    const float spacing = layout.ScaleValue(1.0f);
    const Vector2 textSize = MeasureTextEx(font, text, scaledSize, spacing);
    const Vector2 position = layout.Point(CENTER_X, y);
    DrawTextEx(font, text, { position.x - textSize.x * 0.5f, position.y }, scaledSize, spacing, TEXT_DARK);
}

void SettingsState::render()
{
    RefreshLabels();

    BeginDrawing();

        DrawMenuBackground();
        DrawCenteredText(_("Settings"), TITLE_Y, 60.0f);

        for (const MenuButton& button : buttons)
            button.Draw(layout, font);

        DrawCenteredText(_("Up/down: select | Left/right: change | ESC: back"), HINT_Y, 22.0f);

    EndDrawing();
}
