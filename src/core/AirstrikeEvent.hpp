#pragma once
#include <MapEvent.hpp>
#include <raylib.h>
#include <array>

class AirstrikeEvent : public MapEvent {
    struct Missile { Vector2 position{}; bool active = false; };
    std::array<Missile, 4> missiles{};
    Texture2D texture{};
    float elapsed = 0;
    bool active = false;
    int safeStrip = 0;
public:
    MapEventType Type() const override { return MapEventType::Airstrike; }
    bool ShouldStart(int round) const override { return round >= 20 && round % 3 == 0; }
    bool IsActive() const override { return active; }
    void Start(MainGameState& game, int round) override;
    void Update(MainGameState& game, float dt) override;
    void Render() const override;
};
