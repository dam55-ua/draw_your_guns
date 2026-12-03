#include <AirstrikeEvent.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <algorithm>
#include <cmath>

void AirstrikeEvent::Start(MainGameState&, int round) {
    if (!ShouldStart(round)) return;
    elapsed = 0;
    active = true;
    texture = ResourceManager::Get().GetTexture("assets/sprites/events/misil.png");
    safeStrip = GetRandomValue(0, 4);
    const float strip = GetScreenWidth() / 5.0f;
    int i = 0;
    for (int s = 0; s < 5; ++s) {
        if (s == safeStrip) continue;
        missiles[i++] = {{strip * (s + GetRandomValue(40, 60) / 100.0f), -20}, true};
    }
}

void AirstrikeEvent::Update(MainGameState& game, float dt) {
    if (!active || dt <= 0) return;
    const float previous = elapsed;
    elapsed += dt;
    if (elapsed <= 1.5f) return;
    const float distance = 420 * (elapsed - std::max(previous, 1.5f));
    active = false;
    for (auto& missile : missiles) {
        if (!missile.active) continue;
        // Pasos pequenos para no atravesar jugadores ni terreno.
        float remaining = std::min(distance, GetScreenHeight() + 40.0f);
        while (remaining > 0 && missile.active) {
            const float step = std::min(remaining, 2.0f);
            missile.position.y += step;
            remaining -= step;
            if (game.AirstrikeHitsWater(missile.position)) missile.active = false;
            else if (game.AirstrikeHits(missile.position)) {
                game.ApplyAirstrikeBlast(missile.position, GetScreenWidth() * 0.035f, 40);
                missile.active = false;
            }
        }
        active = active || missile.active;
    }
}

void AirstrikeEvent::Render() const {
    if (!active) return;
    const float strip = GetScreenWidth() / 5.0f;
    if (elapsed <= 1.5f) {
        DrawText("ATAQUE AEREO!", GetScreenWidth()/2-100, 25, 24, MAROON);
        DrawRectangle((int)(safeStrip*strip), 0, (int)strip, GetScreenHeight(), Fade(GREEN, 0.18f));
        for (const auto& m : missiles) DrawLineEx({m.position.x, 0}, {m.position.x, (float)GetScreenHeight()}, 2, Fade(RED, 0.5f));
        return;
    }
    for (const auto& m : missiles) {
        if (!m.active) continue;
        if (texture.id) {
            const float height = 40;
            const float width = height * texture.width / texture.height;
            DrawTexturePro(texture, {0,0,(float)texture.width,(float)texture.height}, {m.position.x,m.position.y,width,height}, {width/2,height/2}, 0, WHITE);
        } else DrawCircleV(m.position, 6, RED);
    }
}
