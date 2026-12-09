#pragma once
#include <MapEvent.hpp>
class WaterRiseEvent : public MapEvent {
    int startRound;
    float remaining = 0;
public:
    explicit WaterRiseEvent(int round = 17) : startRound(round > 0 ? round : 1) {}
    MapEventType Type() const override { return MapEventType::Water; }
    bool ShouldStart(int round) const override { return round >= startRound; }
    bool IsActive() const override { return remaining > 0; }
    void Start(MainGameState& game, int round) override;
    void Update(MainGameState& game, float dt) override;
    void Render() const override {}
};
