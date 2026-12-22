#pragma once
#include <GameState.hpp>
#include <MenuButton.hpp>
#include <UILayout.hpp>

class MainGameState;

class PauseState : public GameState
{
    public:
        explicit PauseState(MainGameState& gameState);

        void init() override {}
        void handleInput() override;
        void update(float deltaTime) override;
        void render() override;

        void pause() override {}
        void resume() override {}

    private:
        enum class Confirm { None, Abandon, Quit };

        MainGameState& game;
        UILayout layout;
        static constexpr int OPTION_COUNT = 4;
        MenuButton buttons[OPTION_COUNT];
        int selected = 0;
        Confirm confirm = Confirm::None;
};
