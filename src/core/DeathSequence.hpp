#pragma once

#include <raylib.h>
#include <vector>
#include <Player.hpp>

struct DeathEvent
{
    Player::Team team;
    Vector2 position;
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