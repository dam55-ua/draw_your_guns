#pragma once
#include <GameState.hpp>
#include <MapEvent.hpp>
#include <MenuButton.hpp>
#include <UILayout.hpp>
#include <array>

// Pantalla previa a la selección de accesorios: se activan los eventos del
// mapa y se ajusta la ronda en la que empieza cada uno.
class EventSelectionState : public GameState {
public:
    explicit EventSelectionState(MapEventConfig config = {});

    void init() override;
    void handleInput() override;
    void update(float deltaTime) override;
    void render() override;
    void pause() override {}
    void resume() override {}

private:
    static constexpr int OPTION_COUNT = 4;

    void Activate(int option);
    void RefreshLabels();
    void DrawCenteredText(const char* text, float centerX, float y, float size, Color color) const;

    MapEventConfig config;
    int focus = 0;
    UILayout layout;
    Font font = {};
    std::array<MenuButton, OPTION_COUNT> buttons;
};
