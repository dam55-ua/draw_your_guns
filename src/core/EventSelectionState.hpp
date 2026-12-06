#pragma once
#include <GameState.hpp>
#include <MapEvent.hpp>
class EventSelectionState : public GameState {
    MapEventConfig config;
    int focus = 0;
public:
    explicit EventSelectionState(MapEventConfig config = {}) : config(config) {}
    void init() override {}
    void handleInput() override;
    void update(float) override {}
    void render() override;
    void pause() override {}
    void resume() override {}
};
