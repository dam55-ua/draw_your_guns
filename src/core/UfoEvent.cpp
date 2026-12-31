#include <UfoEvent.hpp>
#include <AudioManager.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <algorithm>
#include <I18N.hpp>

void UfoEvent::Start(MainGameState& game, int round) {
    if (!ShouldStart(round)) return;
    elapsed = 0;
    attacked = false;
    active = true;
    AudioManager::Get().PlaySfx("events/ufo_arrive.wav");
    AudioManager::Get().PlayLoop("ufo", "events/ufo_hover_loop.wav");
    texture = ResourceManager::Get().GetTexture("assets/sprites/events/ufo.png");
    target = game.GetUfoTarget();
    radius = GetScreenWidth() * 0.12f;
}

void UfoEvent::Update(MainGameState& game, float dt) {
    if (!active) return;
    const float previous = elapsed;
    elapsed += dt;
    AudioManager& audio = AudioManager::Get();
    if (previous < 2.0f && elapsed >= 2.0f) audio.PlaySfx("events/ufo_charge.wav");
    if (!attacked && elapsed >= 2.5f) {
        attacked = true;
        audio.PlaySfx("events/ufo_beam.wav");
        game.ApplyEventBlast(target, radius, 60);
    }
    if (previous < 3.0f && elapsed >= 3.0f) audio.PlaySfx("events/ufo_leave.wav");
    if (elapsed >= 5.0f) {
        active = false;
        audio.StopLoop("ufo");
    } else audio.PlayLoop("ufo", "events/ufo_hover_loop.wav");
}

void UfoEvent::Render() const {
    if (!active) return;
    const float width = 120;
    const float height = texture.id ? width * texture.height / texture.width : 55;
    const float y = GetScreenHeight() * 0.12f;
    float x = target.x;
    if (elapsed < 2) x = -width + (target.x + width) * elapsed / 2;
    if (elapsed > 3) x += (GetScreenWidth() + width - target.x) * (elapsed - 3) / 2;
    if (elapsed >= 2 && elapsed < 3) {
        DrawTriangle({x, y + height/2}, {target.x-radius, target.y}, {target.x+radius, target.y}, Fade(YELLOW, 0.45f));
        if (attacked) DrawCircleV(target, radius, Fade(ORANGE, 0.45f));
    }
    if (texture.id) DrawTexturePro(texture, {0,0,(float)texture.width,(float)texture.height}, {x,y,width,height}, {width/2,height/2}, 0, WHITE);
    else DrawEllipse((int)x,(int)y,width/2,height/2,GRAY);
    DrawText(_("CRAZY UFO!"), GetScreenWidth()/2-75, 20, 24, MAROON);
}
