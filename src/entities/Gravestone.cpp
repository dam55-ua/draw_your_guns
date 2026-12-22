#include "Gravestone.hpp"
#include <AudioManager.hpp>
#include <GameTypes.hpp>
#include <ResourceManager.hpp>

Gravestone::Gravestone(Vector2 feetPosition)
    : position(feetPosition),
      velocityY(0.0f),
      grounded(false)
{
}

void Gravestone::Update(float dt, float groundY)
{
    if (grounded)
    {
        if (groundY > position.y + 1.0f)
        {
            grounded = false;       // han roto el suelo de debajo
        }
        else
        {
            position.y = groundY;
            return;
        }
    }

    velocityY += GameConfig::GRAVITY * dt;
    position.y += velocityY * dt;

    if (position.y >= groundY)
    {
        position.y = groundY;
        velocityY = 0.0f;
        grounded = true;
        AudioManager::Get().PlaySfx("player/gravestone_drop.wav");
    }
}

Rectangle Gravestone::GetBounds() const
{
    return { position.x - GameConfig::GRAVESTONE_WIDTH * 0.5f,
             position.y - GameConfig::GRAVESTONE_HEIGHT,
             GameConfig::GRAVESTONE_WIDTH,
             GameConfig::GRAVESTONE_HEIGHT };
}

void Gravestone::Render() const
{
    const Texture2D texture =
        ResourceManager::Get().GetTexture("assets/sprites/structures/lapida.png");

    const Rectangle bounds = GetBounds();

    if (texture.id == 0)
    {
        DrawRectangleRec(bounds, DARKGRAY);
        return;
    }

    // Recorta el margen transparente del PNG para que la hitbox coincida
    // con la piedra visible.
    const Rectangle source = { 75.0f, 68.0f, 362.0f, 632.0f };

    DrawTexturePro(texture, source, bounds, { 0.0f, 0.0f }, 0.0f, WHITE);
}
