#include <AirstrikeEvent.hpp>
#include <AudioManager.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <algorithm>
#include <cmath>
#include <I18N.hpp>

void AirstrikeEvent::Start(MainGameState&, int round) {
    if (!ShouldStart(round)) return;
    elapsed = 0;
    AudioManager::Get().PlaySfx("events/airstrike_siren.wav");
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
    // Los cuatro misiles empiezan a caer a la vez. Un silbido por oleada.
    if (previous <= 1.5f) {
        AudioManager::Get().PlaySfx("events/plane_flyby.wav");
        AudioManager::Get().PlaySfx("events/missile_whistle.wav");
    }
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
            if (game.AirstrikeHitsWater(missile.position)) {
                AudioManager::Get().PlaySfx("events/splash.wav");
                missile.active = false;
            }
            else if (game.AirstrikeHits(missile.position)) {
                AudioManager::Get().PlaySfx("explosions/large.wav");
                game.ApplyEventBlast(missile.position, GetScreenWidth() * 0.035f, 40);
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
        DrawText(_("AIRSTRIKE!"), GetScreenWidth()/2-100, 25, 24, MAROON);
        const Rectangle zone{safeStrip * strip, 0, strip, (float)GetScreenHeight()};
        DrawRectangleRec(zone, Fade(GREEN, 0.35f));
        DrawRectangleLinesEx(zone, 3, Fade(DARKGREEN, 0.9f));
        const char* label = _("SAFE ZONE");
        const int fontSize = 20;
        const int labelX = (int)(zone.x + (zone.width - MeasureText(label, fontSize)) / 2);
        const int labelY = (int)(zone.height / 2 - fontSize / 2);
        DrawText(label, labelX + 2, labelY + 2, fontSize, Fade(BLACK, 0.6f));
        DrawText(label, labelX, labelY, fontSize, WHITE);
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
