#pragma once
#include <GameState.hpp>
#include <MenuButton.hpp>
#include <UILayout.hpp>
#include <array>

// Pantalla de Configuración. Se abre encima del menú principal.
class SettingsState : public GameState
{
    public:
        SettingsState();

        void init() override;
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void pause() override {}
        void resume() override {}

    private:
        enum Option { LANGUAGE, MASTER_VOLUME, MUSIC_VOLUME, SFX_VOLUME, MUTED, FULLSCREEN, OPTION_COUNT };

        // step (-1 o +1) se usa en volúmenes e idioma; los SI/NO se alternan.
        void ChangeOption(int option, int step);
        void RefreshLabels();
        void DrawCenteredText(const char* text, float y, float size) const;

        UILayout layout;
        Font font = {};
        std::array<MenuButton, OPTION_COUNT> buttons;
        int focus = 0;
};
