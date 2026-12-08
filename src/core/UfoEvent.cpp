#include <UfoEvent.hpp>
#include <MainGameState.hpp>
#include <ResourceManager.hpp>
#include <algorithm>

void UfoEvent::Start(MainGameState& game, int round) {
    if (!ShouldStart(round)) return;
    elapsed = 0;
    attacked = false;
    active = true;
    texture = ResourceManager::Get().GetTexture("assets/sprites/events/ufo.png");
    target = game.GetUfoTarget();
    radius = GetScreenWidth() * 0.12f;
}

void UfoEvent::Update(MainGameState& game, float dt) {
    if (!active) return;
    elapsed += dt;
    if (!attacked && elapsed >= 2.5f) {
        attacked = true;
        game.ApplyEventBlast(target, radius, 60);
    }
    if (elapsed >= 5.0f) active = false;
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
    DrawText("UFO LOCO!", GetScreenWidth()/2-75, 20, 24, MAROON);
}
