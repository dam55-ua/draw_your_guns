#include <WaterRiseEvent.hpp>
#include <AudioManager.hpp>
#include <MainGameState.hpp>
#include <algorithm>
void WaterRiseEvent::Start(MainGameState& game, int round) {
    if (!ShouldStart(round)) return;
    remaining = game.WaterRiseForRound(round, startRound);
    if (IsActive()) {
        AudioManager::Get().PlaySfx("events/water_alarm.wav");
        AudioManager::Get().PlayLoop("water_rise", "events/water_rise_loop.wav");
    }
}
void WaterRiseEvent::Update(MainGameState& game, float dt) {
    if (!IsActive()) return;
    const float step = std::min(remaining, std::max(0.0f, dt) * 40.0f);
    game.RaiseWater(step);
    remaining -= step;
    if (IsActive()) AudioManager::Get().PlayLoop("water_rise", "events/water_rise_loop.wav");
    else AudioManager::Get().StopLoop("water_rise");
}
