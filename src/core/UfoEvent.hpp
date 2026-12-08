#pragma once
#include <MapEvent.hpp>
#include <raylib.h>

class UfoEvent : public MapEvent {
    int startRound;
    float elapsed = 0;
    bool active = false;
    bool attacked = false;
    Texture2D texture{};
    Vector2 target{};
    float radius = 0;
public:
    explicit UfoEvent(int round = 6) : startRound(round > 0 ? round : 1) {}
    MapEventType Type() const override { return MapEventType::Ufo; }
    bool ShouldStart(int round) const override { return round == startRound; }
    bool IsActive() const override { return active; }
    void Start(MainGameState& game, int round) override;
    void Update(MainGameState& game, float dt) override;
    void Render() const override;
};
