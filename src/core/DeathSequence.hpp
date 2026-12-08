#pragma once

#include <raylib.h>
#include <vector>
#include <Player.hpp>

// La posición de la explosión se lee del jugador al explotar (puede haber caído desde que murió).
struct DeathEvent
{
    Player::Team team;
    int playerIndex = -1;
    // Muerte por agua: sin explosión ni lápida; el cuerpo se hunde y se desvanece.
    bool drowned = false;
};

class DeathSequence
{
    public:
        void Start(const std::vector<DeathEvent>& events);
        void Add(const DeathEvent& event);

        bool Update(float deltaTime);
        bool IsActive() const;
        bool HasExploded(int playerIndex) const;
        // Progreso (0..1) del ahogamiento de ese jugador si se está ahogando ahora; -1 si no.
        float DrownProgress(int playerIndex) const;

        const DeathEvent& Current() const;

        void RenderMessage() const;
        void Reset();

    private:
        std::vector<DeathEvent> events;
        size_t currentIndex = 0;
        float timer = 0.0f;
        bool waitingForExplosion = false;
        bool active = false;
};