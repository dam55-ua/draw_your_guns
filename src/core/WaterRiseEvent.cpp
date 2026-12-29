#include <WaterRiseEvent.hpp>
#include <MainGameState.hpp>
#include <algorithm>
void WaterRiseEvent::Start(MainGameState& game, int round) {
    if (ShouldStart(round)) remaining = game.WaterRiseForRound(round, startRound);
}
void WaterRiseEvent::Update(MainGameState& game, float dt) {
    const float step = std::min(remaining, std::max(0.0f, dt) * 40.0f);
    game.RaiseWater(step);
    remaining -= step;
}
