#pragma once
#include <GameTypes.hpp>
#include <Accessory.hpp>
#include <Inventory.hpp>
#include <functional>

class Map;


class Player
{
    public:
        enum class Team { Left, Right };
        enum class Animation { Idle, Walk, Jump };

        Player(Team team, Vector2 feetPosition);

        void ResetTurn();
        void ClearAim();
        void Move(float direction, float dt, float minX, float maxX);
        void Jump();
        // Impulso del jetpack para este fotograma (se aplica en Update).
        void Thrust();
        bool IsThrusting() const { return thrusting; }
        void Update(float dt, float groundY);
        void UpdateAim(Vector2 mousePosition);
        ShotData BuildShot() const;

        bool HasWallAhead(float direction, float deltaTime, const Map& map) const;

        void Render() const;
        // Ahogamiento (progress 0..1): se oscurece hacia azul, se hunde y se desvanece. Sin barra de vida.
        void RenderDrowning(float progress) const;
        static Color GetDrownTint(float progress);
        // Solo el personaje (sin barra de vida), p. ej. para previsualizarlo en menús.
        void RenderCharacter() const { RenderBody(); }
        void RenderAim() const;
        // isBlocked(desde, hasta) corta la trayectoria si ese tramo choca con algo
        // (p. ej. una estructura). Es opcional.
        void RenderTrajectory(float groundY,
                              const std::function<bool(Vector2, Vector2)>& isBlocked = nullptr) const;

        Team GetTeam() const { return team; }
        Vector2 GetPosition() const { return position; }
        Rectangle GetBounds() const;
        // Hitbox de impacto: como GetBounds pero llega hasta la cabeza del fotograma actual.
        // GetBounds sigue siendo la del movimiento y la colocación de estructuras.
        Rectangle GetHitBounds() const;
        float GetHp() const { return hp; }
        bool IsAlive() const { return hp > 0.0f; }
        Item GetSelectedItem() const { return selectedItem; }
        void SetSelectedItem(Item item) { selectedItem = item; }
        void ApplyDamage(float amount);
        Accessory GetAccessory() const { return accessory; }
        void SetAccessory(Accessory value) { accessory = value; }
        float GetRemainingMove() const { return turnMoveBudget; }
        float GetAimAngle() const { return aimAngleDeg; }
        float GetAimPower() const { return aimPower; }
        bool IsAiming() const { return aimPower > 0.0f; }
        // Para disparar hay que estar parado.
        bool CanShoot() const { return IsAiming() && animation != Animation::Walk; }

    private:
        Vector2 GetShoulder() const;
        Vector2 GetHand() const;
        Vector2 GetMuzzle() const;
        float GetAimScreenAngle() const;
        void UpdateAnimation(float dt);
        int GetAnimationFrame() const;
        // Pose de apuntar (quieto en el suelo) y fotograma que se dibuja ahora.
        bool IsInAimPose() const;
        int GetRenderFrame() const;
        // offset desplaza el dibujo y tint se multiplica por todos sus colores (alfa incluido).
        void RenderBody(Vector2 offset = { 0.0f, 0.0f }, Color tint = WHITE) const;
        void RenderAccessory(Vector2 headCenter, Color tint = WHITE) const;
        // Mochila o correa del jetpack sobre el lienzo del fotograma (dest).
        void RenderJetpackLayer(const char* file, Rectangle dest, Color tint) const;
        // Llama animada bajo cada tobera (solo mientras se impulsa).
        void RenderJetpackFlames(Rectangle dest, Color tint) const;
        void RenderArmAndWeapon() const;

        Team team;
        Vector2 position;      // pies del personaje
        Vector2 aimPoint;
        float velocityY;
        float aimAngleDeg;
        float aimPower;
        float turnMoveBudget;
        float hp;
        bool grounded;
        bool facingLeft;
        Accessory accessory;

        Animation animation;
        float animationTime;
        bool movedThisFrame;
        bool thrustRequested = false;
        bool thrusting = false;
        Item selectedItem = Item::Pistol;
};
