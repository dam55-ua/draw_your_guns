#pragma once
#include "MapEvent.hpp"

class WaterRiseEvent : public MapEvent {
    float remaining = 0;
public:
    MapEventType Type() const override { return MapEventType::Water; }
    bool ShouldStart(int round) const override { return round >= 17; }
    void Start(MainGameState& game, int round) override;
    void Update(MainGameState& game, float dt) override;
    void Render() const override;
    bool IsActive() const override { return remaining > 0; }
};
