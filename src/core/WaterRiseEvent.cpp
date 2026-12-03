#include "WaterRiseEvent.hpp"
#include "MainGameState.hpp"
#include <algorithm>

void WaterRiseEvent::Start(MainGameState& game, int round)
{
    remaining = game.WaterRiseForRound(round);
}

void WaterRiseEvent::Update(MainGameState& game, float dt)
{
    const float step = std::min(remaining, std::max(0.0f, dt) * 40.0f);
    game.RaiseWater(step);
    remaining -= step;
}

void WaterRiseEvent::Render() const
{
    DrawText("SUBE EL MAR", GetScreenWidth()/2 - 100, 50, 24, BLUE);
}
