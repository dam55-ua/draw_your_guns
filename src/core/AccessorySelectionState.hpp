#pragma once
#include <GameState.hpp>
#include <MapEvent.hpp>
#include <MenuButton.hpp>
#include <UILayout.hpp>
#include <Player.hpp>
#include <array>

// Pantalla previa a la partida: cada equipo elige el accesorio que llevarán
// sus jugadores. Cuando los dos equipos confirman, empieza la partida.
class AccessorySelectionState : public GameState
{
    public:
        explicit AccessorySelectionState(MapEventConfig config = {});
        ~AccessorySelectionState() = default;

        void init() override;
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void pause() override {}
        void resume() override {}

    private:
        // Controles de teclado de un equipo.
        struct Keys
        {
            int previous;
            int next;
            int confirm;
        };

        struct TeamPicker
        {
            Player::Team team;
            Player preview;
            Keys keys;
            int index = 0;
            bool confirmed = false;
            MenuButton previousButton;
            MenuButton nextButton;
            MenuButton confirmButton;
            Rectangle panel;  // coordenadas de diseño
        };

        static TeamPicker MakePicker(Player::Team team, Keys keys, float panelX);

        void ChangeAccessory(TeamPicker& picker, int step);
        void ToggleConfirm(TeamPicker& picker);
        bool AllConfirmed() const;

        void DrawPanel(const TeamPicker& picker) const;
        void DrawPreview(const TeamPicker& picker) const;
        void DrawCenteredText(const char* text, float centerX, float y, float size, Color color) const;

        MapEventConfig config;
        UILayout layout;
        Font font = {};
        std::array<TeamPicker, 2> pickers;
        float startTimer = 0.0f;  // cuenta atrás cuando todos han confirmado
};
