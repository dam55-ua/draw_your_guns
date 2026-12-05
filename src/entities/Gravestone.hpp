#pragma once
#include <raylib.h>

class Gravestone
{
    public:
        explicit Gravestone(Vector2 feetPosition);

        void Update(float dt, float groundY);
        void Render() const;

        Rectangle GetBounds() const;
        Vector2 GetPosition() const { return position; }

    private:
        Vector2 position;   // centro de la base (los pies)
        float velocityY;
        bool grounded;
};
