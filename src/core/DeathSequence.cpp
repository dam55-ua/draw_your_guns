#include "DeathSequence.hpp"
#include <GameTypes.hpp>
#include <I18N.hpp>

void DeathSequence::Start(const std::vector<DeathEvent>& newEvents)
{
    if (newEvents.empty()) return;

    if (!active)
    {
        currentIndex = events.size();
        waitingForExplosion = false;
        timer = GameConfig::DEATH_MESSAGE_DURATION;
        active = true;
    }

    events.insert(events.end(), newEvents.begin(), newEvents.end());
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

    // El mensaje ha terminado: toca explotar (o ahogar) al jugador actual.
    if (!waitingForExplosion)
    {
        waitingForExplosion = true;
        timer = events[currentIndex].drowned ? GameConfig::DROWN_DURATION
                                             : GameConfig::DEATH_EXPLOSION_WAIT;
        return true;
    }

    // La explosión ya se ha hecho: pasamos al siguiente muerto.
    currentIndex++;

    if (currentIndex >= events.size())
    {
        active = false;
        waitingForExplosion = false;
        timer = 0.0f;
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

bool DeathSequence::HasExploded(int playerIndex) const
{
    if (playerIndex < 0) return false;

    for (size_t i = 0; i < currentIndex && i < events.size(); ++i)
    {
        if (events[i].playerIndex == playerIndex) return true;
    }

    if (waitingForExplosion && currentIndex < events.size() &&
        events[currentIndex].playerIndex == playerIndex)
    {
        return true;
    }

    return false;
}

float DeathSequence::DrownProgress(int playerIndex) const
{
    if (!active || !waitingForExplosion || currentIndex >= events.size()) return -1.0f;

    const DeathEvent& event = events[currentIndex];
    if (!event.drowned || event.playerIndex != playerIndex) return -1.0f;

    const float progress = 1.0f - timer / GameConfig::DROWN_DURATION;
    if (progress < 0.0f) return 0.0f;
    if (progress > 1.0f) return 1.0f;
    return progress;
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

    const char* text = _("Red player eliminated");
    Color color = RED;

    if (event.team == Player::Team::Left)
    {
        text = _("Blue player eliminated");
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