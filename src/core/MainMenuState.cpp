#include <MainMenuState.hpp>
#include <HowToPlayState.hpp>
#include <SettingsState.hpp>
#include <EventSelectionState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <raylib.h>
#include <memory>
#include <vector>
#include <I18N.hpp>

MainMenuState::MainMenuState()
    : buttons{
        MenuButton("", { 760.0f, 130.0f, 450.0f, 86.0f }),
        MenuButton("", { 760.0f, 236.0f, 450.0f, 86.0f }),
        MenuButton("", { 760.0f, 342.0f, 450.0f, 86.0f }),
        MenuButton("", { 760.0f, 448.0f, 450.0f, 86.0f })
      }
{
}

void MainMenuState::init()
{
    LoadResources();
    layout.Update();
    RefreshLabels();

    focusIndex = 0;
    activateFocused = false;

    // Los submenús no piden otra pista, así que esta sigue sonando en ellos.
    AudioManager::Get().PlayMusic("music/menu.ogg");
}

void MainMenuState::resume()
{
    RefreshLabels();
}

void MainMenuState::RefreshLabels()
{
    buttons[0].SetLabel(_("Play"));
    buttons[1].SetLabel(_("How to play"));
    buttons[2].SetLabel(_("Settings"));
    buttons[3].SetLabel(_("Exit"));
}

void MainMenuState::LoadResources()
{
    font = ResourceManager::Get().GetFont(
        "assets/fonts/LilitaOne-Regular.ttf", 128);

    const Font defaultFont = GetFontDefault();

    if (font.texture.id != 0 &&
        font.texture.id != defaultFont.texture.id)
    {
        SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    }

    logo = ResourceManager::Get().GetTexture(
        "assets/sprites/ui/menu.png");

    if (logo.id > 0)
    {
        SetTextureFilter(logo, TEXTURE_FILTER_BILINEAR);
    }
}

void MainMenuState::handleInput()
{
    const int count = static_cast<int>(buttons.size());
    const int previousFocus = focusIndex;

    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        focusIndex = (focusIndex + 1) % count;
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        focusIndex = (focusIndex + count - 1) % count;
    if (focusIndex != previousFocus)
        AudioManager::Get().PlaySfx("ui/hover.wav");

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
        activateFocused = true;

    if (IsKeyPressed(KEY_ESCAPE))
        state_machine->remove_state(true);
}

void MainMenuState::update(float deltaTime)
{
    (void)deltaTime;
    layout.Update();

    int pressed = -1;

    for (int i = 0; i < static_cast<int>(buttons.size()); ++i)
    {
        const bool focused = (i == focusIndex);
        const bool activated = activateFocused && focused;

        if (buttons[i].Update(layout, focused, activated))
            pressed = i;
    }

    activateFocused = false;

    // SALIR no suena: el juego se cierra en el acto.
    if (pressed == 0) AudioManager::Get().PlaySfx("ui/confirm.wav");
    if (pressed == 1 || pressed == 2) AudioManager::Get().PlaySfx("ui/open_menu.wav");

    switch (pressed)
    {
        case 0: state_machine->add_state(std::make_unique<EventSelectionState>(), true); break;
        case 1: state_machine->add_state(std::make_unique<HowToPlayState>(), false); break;
        case 2: state_machine->add_state(std::make_unique<SettingsState>(), false); break;
        case 3: state_machine->remove_state(true); break;
        default: break;
    }
}

void MainMenuState::DrawLogo() const
{
    if (logo.id == 0) return;   // no hay PNG, no se dibuja nada

    const Rectangle dst = layout.Rect(30.0f, 100.0f, 690.0f, 385.0f);
    const Rectangle src = { 0.0f, 0.0f,
                            static_cast<float>(logo.width),
                            static_cast<float>(logo.height) };

    DrawTexturePro(logo, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
}

void MainMenuState::render()
{
    BeginDrawing();

        DrawMenuBackground();
        DrawLogo();

        for (const MenuButton& button : buttons)
            button.Draw(layout, font);

    EndDrawing();
}