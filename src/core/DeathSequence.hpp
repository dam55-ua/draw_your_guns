#pragma once

#include <raylib.h>
#include <vector>
#include <Player.hpp>

// La posición de la explosión se lee del jugador al explotar (puede haber caído desde que murió).
struct DeathEvent
{
    Player::Team team;
    int playerIndex = -1;
};

class DeathSequence
{
    public:
        void Start(const std::vector<DeathEvent>& events);
        void Add(const DeathEvent& event);

        bool Update(float deltaTime);
        bool IsActive() const;
        bool HasExploded(int playerIndex) const;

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