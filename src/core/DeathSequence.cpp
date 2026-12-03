#include "DeathSequence.hpp"
#include <GameTypes.hpp>

void DeathSequence::Start(const std::vector<DeathEvent>& newEvents)
{
    Reset();

    events = newEvents;
    active = !events.empty();

    if (active)
    {
        timer = GameConfig::DEATH_EVENT_DURATION;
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

    currentIndex++;

    if (currentIndex >= events.size())
    {
        Reset();
        return false;
    }

    timer = GameConfig::DEATH_EVENT_DURATION;
    return true;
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
    active = false;
}