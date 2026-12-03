#include "DeathSequence.hpp"
#include <GameTypes.hpp>

void DeathSequence::Start(const std::vector<DeathEvent>& newEvents)
{
    Reset();

    events = newEvents;
    active = !events.empty();

    if (active)
    {
        timer = GameConfig::DEATH_MESSAGE_DURATION;
    }
}

void DeathSequence::Add(const DeathEvent& event)
{
    events.push_back(event);
}

bool DeathSequence::Update(float deltaTime)
{
    if (!active) return false;

    timer -= deltaTime;

    if (timer > 0.0f) return false;

    // El mensaje ha terminado: toca explotar al jugador actual.
    if (!waitingForExplosion)
    {
        waitingForExplosion = true;
        timer = GameConfig::DEATH_EXPLOSION_WAIT;
        return true;
    }

    // La explosión ya se ha hecho: pasamos al siguiente muerto.
    currentIndex++;

    if (currentIndex >= events.size())
    {
        Reset();
        return false;
    }

    waitingForExplosion = false;
    timer = GameConfig::DEATH_MESSAGE_DURATION;
    return false;
}

bool DeathSequence::IsActive() const
{
    return active;
}

const DeathEvent& DeathSequence::Current() const
{
    return events[currentIndex];
}

void DeathSequence::RenderMessage() const
{
    if (!active) return;
    if (waitingForExplosion) return;
    if (currentIndex >= events.size()) return;

    const DeathEvent& event = events[currentIndex];

    const char* text = "Jugador rojo eliminado";
    Color color = RED;

    if (event.team == Player::Team::Left)
    {
        text = "Jugador azul eliminado";
        color = BLUE;
    }

    const int fontSize = 32;
    const int textWidth = MeasureText(text, fontSize);
    const int x = (GetScreenWidth() - textWidth) / 2;
    const int y = 80;

    DrawRectangle(
        x - 12,
        y - 8,
        textWidth + 24,
        fontSize + 16,
        Fade(BLACK, 0.5f)
    );

    DrawText(text, x, y, fontSize, color);
}

void DeathSequence::Reset()
{
    events.clear();
    currentIndex = 0;
    timer = 0.0f;
    waitingForExplosion = false;
    active = false;
}