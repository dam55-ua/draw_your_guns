#include <Player.hpp>
#include <AudioManager.hpp>
#include <ResourceManager.hpp>
#include <Weapon.hpp>
#include <algorithm>
#include <cmath>
#include "map/Map.hpp" 


namespace
{
    Vector2 Normalize(Vector2 v)
    {
        const float length = std::sqrt(v.x * v.x + v.y * v.y);
        if (length <= 0.0001f) return { 0.0f, 0.0f };
        return { v.x / length, v.y / length };
    }

    // Datos de assets/sprites/sprites.json (unidades de juego; el PNG está a escala x4).
    struct AnimationSheet
    {
        const char* file;
        const char* mask;
        int frames;
        float fps;
        const float* headY;   // centro de la cabeza (Y en el frame) por cada frame; X siempre 24
    };

    const float IDLE_HEADS[] = { 18.0f, 18.5f, 19.0f, 18.5f };
    const float WALK_HEADS[] = { 18.0f, 17.22f, 17.22f, 18.0f, 17.22f, 17.22f };
    const float JUMP_HEADS[] = { 23.0f, 16.5f, 17.5f };
    const float AIM_HEADS[]  = { 18.0f };
    const float HEAD_X = 24.0f;

    const float SPRITE_SCALE = 4.0f;
    const Vector2 FRAME_SIZE = { 48.0f, 64.0f };
    const Vector2 FEET_IN_FRAME = { 24.0f, 60.0f };

    const AnimationSheet IDLE_SHEET = { "assets/sprites/player/player_quieto.png",
                                        "assets/sprites/player/player_quieto_equipo.png", 4, 4.0f, IDLE_HEADS };
    const AnimationSheet WALK_SHEET = { "assets/sprites/player/player_andar.png",
                                        "assets/sprites/player/player_andar_equipo.png", 6, 12.0f, WALK_HEADS };
    const AnimationSheet JUMP_SHEET = { "assets/sprites/player/player_saltar.png",
                                        "assets/sprites/player/player_saltar_equipo.png", 3, 8.0f, JUMP_HEADS };
    const AnimationSheet AIM_SHEET  = { "assets/sprites/player/player_apuntar.png",
                                        "assets/sprites/player/player_apuntar_equipo.png", 1, 1.0f, AIM_HEADS };

    const AnimationSheet& SelectSheet(bool aimPose, Player::Animation animation)
    {
        if (aimPose) return AIM_SHEET;
        if (animation == Player::Animation::Walk) return WALK_SHEET;
        if (animation == Player::Animation::Jump) return JUMP_SHEET;
        return IDLE_SHEET;
    }

    // Cara por defecto (mira a la derecha), centrada en la cabeza.
    const char* FACE_FILE = "assets/sprites/player/cara_defecto.png";
    const Vector2 FACE_SIZE = { 20.0f, 20.0f };

    // Accesorio de cabeza: su head_center se coloca sobre el centro de la cabeza.
    const Vector2 ACCESSORY_SIZE = { 40.0f, 40.0f };
    const Vector2 ACCESSORY_HEAD_CENTER = { 20.0f, 29.0f };

    // Altura de la barra de vida respecto a los pies.
    const float HP_BAR_OFFSET_Y = 76.0f;

    // Brazo: apunta a la derecha y gira sobre el hombro.
    const char* ARM_FILE = "assets/sprites/player/brazo.png";
    const char* ARM_MASK = "assets/sprites/player/brazo_equipo.png";
    const Vector2 ARM_SIZE = { 22.0f, 10.0f };
    const Vector2 ARM_PIVOT = { 4.0f, 5.0f };
    const Vector2 ARM_HAND = { 16.0f, 5.0f };
    const Vector2 SHOULDER_IN_FRAME = { 26.5f, 32.0f };

    // Jetpack (sprites.json -> jetpack): mochila detrás del cuerpo y correa
    // delante, en el mismo lienzo que un fotograma. Siguen el balanceo
    // desplazándose en Y por (heads[i].y - 18).
    const char* JETPACK_BACK_FILE = "assets/sprites/player/jetpack.png";
    const char* JETPACK_STRAP_FILE = "assets/sprites/player/jetpack_correa.png";
    const float JETPACK_HEAD_REST_Y = 18.0f;

    // Llama: tira de 4 fotogramas de 12x22 u a 16 fps, apuntando hacia abajo.
    // Su punto FLAME_ORIGIN va sobre cada tobera (coordenadas del fotograma).
    const char* JETPACK_FLAME_FILE = "assets/sprites/effects/jetpack_llama.png";
    const Vector2 FLAME_FRAME_SIZE = { 12.0f, 22.0f };
    const int FLAME_FRAMES = 4;
    const float FLAME_FPS = 16.0f;
    const Vector2 FLAME_ORIGIN = { 6.0f, 0.5f };
    const Vector2 JETPACK_NOZZLES[] = { { 10.5f, 53.0f }, { 6.5f, 51.0f } };

    Vector2 Rotate(Vector2 v, float angleDeg)
    {
        const float rad = angleDeg * DEG2RAD;
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        return { v.x * c - v.y * s, v.x * s + v.y * c };
    }
}

Player::Player(Team team, Vector2 feetPosition)
    : team(team),
      position(feetPosition),
      aimPoint{ 0.0f, 0.0f },
      velocityY(0.0f),
      aimAngleDeg(0.0f),
      aimPower(0.0f),
      turnMoveBudget(0.0f),
      hp(GameConfig::PLAYER_MAX_HP),
      grounded(true),
      facingLeft(team == Team::Right),
      accessory(Accessory::None),
      animation(Animation::Idle),
      animationTime(0.0f),
      movedThisFrame(false)
{
}

void Player::ResetTurn()
{
    turnMoveBudget = GameConfig::TURN_MOVE_BUDGET;
    distanceToStep = 0.0f;
    aimAngleDeg = 0.0f;
    aimPower = 0.0f;
    aimPoint = { 0.0f, 0.0f };
}

void Player::ClearAim()
{
    aimAngleDeg = 0.0f;
    aimPower = 0.0f;
}

void Player::Move(float direction, float dt, float minX, float maxX, const Map& map)
{
    if (!IsAlive() || direction == 0.0f || turnMoveBudget <= 0.0f) return;

    float step = direction * GameConfig::MOVE_SPEED * dt;
    if (std::fabs(step) > turnMoveBudget) step = (step > 0.0f) ? turnMoveBudget : -turnMoveBudget;

    float newX = position.x + step;
    if (newX < minX) newX = minX;
    if (newX > maxX) newX = maxX;

    // Comprobar toda la franja que barre el cuerpo, también bajo un saliente.
    const Rectangle body = GetBounds();
    const float dx = newX - position.x;
    if (dx == 0.0f) return;
    const float side = dx > 0 ? body.x + body.width : body.x + dx;
    const float stepHeight = grounded ? GameConfig::MAX_STEP_HEIGHT : 0.0f;
    if (map.checkCollision({side, body.y, std::fabs(dx), body.height - stepHeight})) return;

    // Solo andando se puede subir un escalón, y debe quedar espacio para la cabeza.
    if (grounded)
    {
        for (float y = std::ceil(position.y - stepHeight); y < position.y; ++y)
        {
            if (!map.checkCollision({side, y, std::fabs(dx), 1.0f})) continue;
            const float top = y - body.height;
            if (map.checkCollision({std::min(body.x, body.x + dx), top,
                                    body.width + std::fabs(dx), body.y - top})) return;
            position.y = y;
            break;
        }
    }

    turnMoveBudget -= std::fabs(dx);
    if (grounded) distanceToStep -= std::fabs(dx);
    if (turnMoveBudget <= 0.0f)
        AudioManager::Get().PlaySfx("player/move_budget_empty.wav");
    movedThisFrame = true;
    facingLeft = (direction < 0.0f);
    position.x = newX;
}

void Player::Jump()
{
    if (!IsAlive() || !grounded) return;
    velocityY = -GameConfig::JUMP_SPEED;
    AudioManager::Get().PlaySfx("player/jump.wav");
    grounded = false;
}

void Player::Thrust()
{
    if (!IsAlive()) return;
    thrustRequested = true;
    grounded = false;   // despega aunque estuviera en el suelo
}

void Player::Update(float dt, float groundY, const Map& map)
{
    // El impulso solo dura el fotograma en que se pidió; se guarda en
    // 'thrusting' para que el dibujado sepa si hay que pintar la llama.
    thrusting = thrustRequested;
    thrustRequested = false;

    const bool walking = grounded && movedThisFrame;
    UpdateAnimation(dt);

    const Rectangle body = GetBounds();
    if (grounded)
    {
        // También hay apoyo si solo un extremo de los pies toca el borde.
        const float row = std::ceil(position.y);
        if (map.checkCollision({body.x, row, body.width, 1.0f}))
            groundY = std::min(groundY, row);
        if (groundY > position.y + 1.0f)
        {
            grounded = false;      // ya no hay suelo debajo
        }
        else
        {
            position.y = groundY;  // está andando sobre superficie
        }
    }

    // Esperar a comprobar el apoyo: al salir de un borde ya no hay pisada.
    if (grounded)
    {
        if (walking && distanceToStep <= 0.0f)
        {
            AudioManager::Get().PlaySfxVariant("player/step", 3);
            distanceToStep = 48.0f;
        }
        return;
    }

    if (thrusting)
    {
        velocityY -= GameConfig::JETPACK_THRUST * dt;
    }
    velocityY += GameConfig::GRAVITY * dt;
    if (thrusting && velocityY < -GameConfig::JETPACK_MAX_RISE_SPEED)
    {
        velocityY = -GameConfig::JETPACK_MAX_RISE_SPEED;
    }
    const float nextY = position.y + velocityY * dt;
    // Recorrer las filas cruzadas evita saltarse techos o suelos finos entre frames.
    if (velocityY < 0.0f)
    {
        for (float y = std::ceil(body.y) - 1; y >= std::floor(nextY - body.height); --y)
        {
            if (!map.checkCollision({body.x, y, body.width, 1.0f})) continue;
            position.y = y + 1 + body.height;
            velocityY = 0.0f;
            return;
        }
    }
    else
    {
        for (float y = std::floor(position.y); y <= std::min(nextY, groundY); ++y)
        {
            if (!map.checkCollision({body.x, y, body.width, 1.0f})) continue;
            groundY = y;
            break;
        }
    }
    position.y = nextY;

    // Techo: el sprite completo no puede salir por arriba de la pantalla.
    if (position.y < FEET_IN_FRAME.y)
    {
        position.y = FEET_IN_FRAME.y;
        if (velocityY < 0.0f) velocityY = 0.0f;
    }

    if (position.y >= groundY)
    {
        position.y = groundY;
        velocityY = 0.0f;
        grounded = true;
        if (IsAlive() && groundY < map.getWaterTopY())
            AudioManager::Get().PlaySfx("player/land.wav");
    }
}

void Player::UpdateAnimation(float dt)
{
    Animation next = Animation::Idle;
    if (!grounded) next = Animation::Jump;
    else if (movedThisFrame) next = Animation::Walk;
    movedThisFrame = false;

    if (next != animation)
    {
        animation = next;
        animationTime = 0.0f;
    }
    animationTime += dt;
}

int Player::GetAnimationFrame() const
{
    switch (animation)
    {
        case Animation::Jump:
            // 0: impulso, 1: subiendo, 2: cayendo
            if (animationTime < 1.0f / JUMP_SHEET.fps) return 0;
            return (velocityY < 0.0f) ? 1 : 2;
        case Animation::Walk:
            return static_cast<int>(animationTime * WALK_SHEET.fps) % WALK_SHEET.frames;
        case Animation::Idle:
        default:
            return static_cast<int>(animationTime * IDLE_SHEET.fps) % IDLE_SHEET.frames;
    }
}

void Player::UpdateAim(Vector2 mousePosition)
{
    if (!IsAlive())
    {
        ClearAim();
        return;
    }

    // Se puede apuntar en cualquier dirección. Andando mira hacia donde anda; parado, hacia el ratón.
    if (!movedThisFrame) facingLeft = (mousePosition.x < position.x);

    // El jetpack no dispara: no hay apuntado (ni brazo, ni trayectoria).
    if (selectedItem == Item::Jetpack)
    {
        ClearAim();
        return;
    }

    const Vector2 shoulder = GetShoulder();
    const Vector2 toMouse = { mousePosition.x - shoulder.x, mousePosition.y - shoulder.y };
    const float distance = std::sqrt(toMouse.x * toMouse.x + toMouse.y * toMouse.y);
    if (distance < 1.0f)
    {
        aimPower = 0.0f;
        return;
    }

    aimPower = (distance > GameConfig::MAX_POWER) ? GameConfig::MAX_POWER : distance;
    aimPoint = mousePosition;

    const Vector2 direction = Normalize(toMouse);
    aimAngleDeg = std::atan2(-direction.y, direction.x) * RAD2DEG;
    if (aimAngleDeg < 0.0f) aimAngleDeg += 360.0f;
}

ShotData Player::BuildShot() const
{
    ShotData shot;
    if (!IsAiming()) return shot;

    const Vector2 shoulder = GetShoulder();
    const Vector2 toMouse = { aimPoint.x - shoulder.x, aimPoint.y - shoulder.y };
    const Vector2 direction = Normalize(toMouse);

    // Sale por la boca del arma, con la dirección de la línea de apuntado.
    const Weapon weapon(selectedItem);
    const WeaponStats& stats = weapon.GetStats();

    // La pistola usa velocidad fija; el resto usa potencia * escala.
    float speed = aimPower * stats.speedScale;
    if (stats.fixedSpeed > 0.0f) speed = stats.fixedSpeed;

    shot.origin = GetMuzzle();
    shot.velocity = { direction.x * speed, direction.y * speed };
    shot.gravity = GameConfig::GRAVITY * stats.gravityScale;
    shot.angleDeg = aimAngleDeg;
    shot.power = aimPower;
    return shot;
}

Vector2 Player::GetShoulder() const
{
    const float shoulderX = facingLeft ? FRAME_SIZE.x - SHOULDER_IN_FRAME.x
                                       : SHOULDER_IN_FRAME.x;
    return { position.x - FEET_IN_FRAME.x + shoulderX,
             position.y - FEET_IN_FRAME.y + SHOULDER_IN_FRAME.y };
}

float Player::GetAimScreenAngle() const
{
    if (!IsAiming()) return facingLeft ? 180.0f : 0.0f;
    const Vector2 shoulder = GetShoulder();
    return std::atan2(aimPoint.y - shoulder.y, aimPoint.x - shoulder.x) * RAD2DEG;
}

Vector2 Player::GetHand() const
{
    const Vector2 shoulder = GetShoulder();
    const Vector2 offset = Rotate({ ARM_HAND.x - ARM_PIVOT.x, 0.0f }, GetAimScreenAngle());
    return { shoulder.x + offset.x, shoulder.y + offset.y };
}

Vector2 Player::GetMuzzle() const
{
    // El muzzle sale del grip del arma elegida.
    const Weapon weapon(selectedItem);
    const WeaponStats& stats = weapon.GetStats();
    const float scale = stats.weaponWidth / stats.textureWidthPx;
    // Mirando a la izquierda el arma va volteada en vertical: se invierte la Y local.
    const float flipY = facingLeft ? -1.0f : 1.0f;
    const Vector2 local = { (stats.muzzlePx.x - stats.gripPx.x) * scale,
                            (stats.muzzlePx.y - stats.gripPx.y) * scale * flipY };
    const Vector2 hand = GetHand();
    const Vector2 offset = Rotate(local, GetAimScreenAngle());
    return { hand.x + offset.x, hand.y + offset.y };
}

Rectangle Player::GetBounds() const
{
    return { position.x - GameConfig::PLAYER_WIDTH * 0.5f,
             position.y - GameConfig::PLAYER_HEIGHT,
             GameConfig::PLAYER_WIDTH,
             GameConfig::PLAYER_HEIGHT };
}

Rectangle Player::GetHitBounds() const
{
    // Desde los pies hasta lo alto de la cabeza del fotograma que se ve ahora.
    const float headTop = position.y - FEET_IN_FRAME.y + SelectSheet(IsInAimPose(), animation).headY[GetRenderFrame()]
                        - FACE_SIZE.y * 0.5f;
    const float height = std::max(GameConfig::PLAYER_HEIGHT, position.y - headTop);

    return { position.x - GameConfig::PLAYER_WIDTH * 0.5f,
             position.y - height,
             GameConfig::PLAYER_WIDTH,
             height };
}

bool Player::IsInAimPose() const
{
    // Andando se ve la animación de andar aunque apunte; el disparo sale igual del arma.
    return IsAiming() && grounded && animation != Animation::Walk;
}

int Player::GetRenderFrame() const
{
    return IsInAimPose() ? 0 : GetAnimationFrame();
}

void Player::ApplyDamage(float amount)
{
    const float previousHp = hp;
    hp -= amount;
    if (hp < 0.0f) hp = 0.0f;
    if (hp < previousHp)
    {
        if (IsAlive()) AudioManager::Get().PlaySfxVariant("player/hurt", 3);
        else AudioManager::Get().PlaySfx("player/death.wav");
    }
    if (!IsAlive()) ClearAim();
}

void Player::RenderBody(Vector2 offset, Color tint) const
{
    const bool aimPose = IsInAimPose();
    const AnimationSheet& sheet = SelectSheet(IsInAimPose(), animation);

    ResourceManager& resources = ResourceManager::Get();
    const Texture2D body = resources.GetTexture(sheet.file);
    const Texture2D mask = resources.GetTexture(sheet.mask);

    const float frameW = FRAME_SIZE.x * SPRITE_SCALE;
    const float frameH = FRAME_SIZE.y * SPRITE_SCALE;

    // Ancho negativo en el origen = sprite volteado en horizontal.
    const int frame = GetRenderFrame();
    const Rectangle source = { frame * frameW, 0.0f,
                               facingLeft ? -frameW : frameW, frameH };
    const Rectangle dest = { position.x + offset.x - FEET_IN_FRAME.x,
                             position.y + offset.y - FEET_IN_FRAME.y,
                             FRAME_SIZE.x, FRAME_SIZE.y };
    const Color teamColor = ColorTint((team == Team::Left) ? BLUE : RED, tint);

    // Orden: llama -> mochila -> personaje -> correa.
    const bool jetpack = (selectedItem == Item::Jetpack);
    const Rectangle jetpackDest = { dest.x, dest.y + sheet.headY[frame] - JETPACK_HEAD_REST_Y,
                                    dest.width, dest.height };
    if (jetpack && thrusting) RenderJetpackFlames(jetpackDest, tint);
    if (jetpack) RenderJetpackLayer(JETPACK_BACK_FILE, jetpackDest, tint);

    DrawTexturePro(body, source, dest, { 0.0f, 0.0f }, 0.0f, tint);
    DrawTexturePro(mask, source, dest, { 0.0f, 0.0f }, 0.0f, teamColor);

    if (jetpack) RenderJetpackLayer(JETPACK_STRAP_FILE, jetpackDest, tint);

    const Texture2D face = resources.GetTexture(FACE_FILE);
    const float faceW = static_cast<float>(face.width);
    const Rectangle faceSource = { 0.0f, 0.0f, facingLeft ? -faceW : faceW,
                                   static_cast<float>(face.height) };
    const float headX = facingLeft ? FRAME_SIZE.x - HEAD_X : HEAD_X;
    const Vector2 headCenter = { dest.x + headX, dest.y + sheet.headY[frame] };
    const Rectangle faceDest = { headCenter.x - FACE_SIZE.x * 0.5f,
                                 headCenter.y - FACE_SIZE.y * 0.5f,
                                 FACE_SIZE.x, FACE_SIZE.y };
    DrawTexturePro(face, faceSource, faceDest, { 0.0f, 0.0f }, 0.0f, tint);

    RenderAccessory(headCenter, tint);

    if (aimPose) RenderArmAndWeapon();
}

void Player::RenderJetpackLayer(const char* file, Rectangle dest, Color tint) const
{
    const Texture2D texture = ResourceManager::Get().GetTexture(file, true);
    if (texture.id == 0) return;

    // Volteado junto al personaje (ancho negativo en el origen).
    const float width = static_cast<float>(texture.width);
    const Rectangle source = { 0.0f, 0.0f, facingLeft ? -width : width,
                               static_cast<float>(texture.height) };
    DrawTexturePro(texture, source, dest, { 0.0f, 0.0f }, 0.0f, tint);
}

void Player::RenderJetpackFlames(Rectangle dest, Color tint) const
{
    const Texture2D texture = ResourceManager::Get().GetTexture(JETPACK_FLAME_FILE, true);
    if (texture.id == 0) return;

    const int frame = static_cast<int>(animationTime * FLAME_FPS) % FLAME_FRAMES;
    const float frameW = FLAME_FRAME_SIZE.x * SPRITE_SCALE;
    const float frameH = FLAME_FRAME_SIZE.y * SPRITE_SCALE;
    const Rectangle source = { frame * frameW, 0.0f,
                               facingLeft ? -frameW : frameW, frameH };

    for (const Vector2& nozzle : JETPACK_NOZZLES)
    {
        // Mirando a la izquierda la tobera se refleja dentro del fotograma.
        const float nozzleX = facingLeft ? FRAME_SIZE.x - nozzle.x : nozzle.x;
        const float originX = facingLeft ? FLAME_FRAME_SIZE.x - FLAME_ORIGIN.x : FLAME_ORIGIN.x;
        const Rectangle flameDest = { dest.x + nozzleX - originX,
                                      dest.y + nozzle.y - FLAME_ORIGIN.y,
                                      FLAME_FRAME_SIZE.x, FLAME_FRAME_SIZE.y };
        DrawTexturePro(texture, source, flameDest, { 0.0f, 0.0f }, 0.0f, tint);
    }
}

void Player::RenderAccessory(Vector2 headCenter, Color tint) const
{
    const char* file = GetAccessoryFile(accessory);
    if (file == nullptr) return;

    const Texture2D texture = ResourceManager::Get().GetTexture(file);
    if (texture.id == 0) return;

    // Volteado igual que la cara para que mire hacia el mismo lado.
    const float width = static_cast<float>(texture.width);
    const Rectangle source = { 0.0f, 0.0f, facingLeft ? -width : width,
                               static_cast<float>(texture.height) };
    const Rectangle dest = { headCenter.x - ACCESSORY_HEAD_CENTER.x,
                             headCenter.y - ACCESSORY_HEAD_CENTER.y,
                             ACCESSORY_SIZE.x, ACCESSORY_SIZE.y };
    DrawTexturePro(texture, source, dest, { 0.0f, 0.0f }, 0.0f, tint);
}

void Player::RenderArmAndWeapon() const
{
    ResourceManager& resources = ResourceManager::Get();
    const float angle = GetAimScreenAngle();
    const Color teamColor = (team == Team::Left) ? BLUE : RED;

    // Dibuja el arma elegida en la mano. Mirando a la izquierda se voltea en vertical
    // para que no quede boca abajo al girar.
    const Weapon weapon(selectedItem);
    const WeaponStats& stats = weapon.GetStats();
    const Texture2D texture = resources.GetTexture(stats.weaponTexture);
    if (texture.id != 0)
    {
        const float scale = stats.weaponWidth / static_cast<float>(texture.width);
        const float height = texture.height * scale;
        const Vector2 hand = GetHand();
        const Rectangle source = { 0.0f, 0.0f, static_cast<float>(texture.width),
                                   facingLeft ? -static_cast<float>(texture.height)
                                              : static_cast<float>(texture.height) };
        const Vector2 origin = { stats.gripPx.x * scale,
                                 facingLeft ? height - stats.gripPx.y * scale
                                            : stats.gripPx.y * scale };
        DrawTexturePro(texture, source, { hand.x, hand.y, stats.weaponWidth, height }, origin, angle, WHITE);
    }

    const Texture2D arm = resources.GetTexture(ARM_FILE);
    const Texture2D armMask = resources.GetTexture(ARM_MASK);
    const Vector2 shoulder = GetShoulder();
    const float armW = ARM_SIZE.x * SPRITE_SCALE;
    const float armH = ARM_SIZE.y * SPRITE_SCALE;
    const Rectangle source = { 0.0f, 0.0f, armW, facingLeft ? -armH : armH };
    const Rectangle dest = { shoulder.x, shoulder.y, ARM_SIZE.x, ARM_SIZE.y };
    const Vector2 origin = { ARM_PIVOT.x, facingLeft ? ARM_SIZE.y - ARM_PIVOT.y : ARM_PIVOT.y };

    DrawTexturePro(arm, source, dest, origin, angle, WHITE);
    DrawTexturePro(armMask, source, dest, origin, angle, teamColor);
}

void Player::Render() const
{
    const Rectangle bounds = GetBounds();

    RenderBody();

    // Por encima del accesorio más alto (chistera), para que no lo tape.
    const float hpY = position.y - HP_BAR_OFFSET_Y;
    const Rectangle hpBack = { bounds.x, hpY, bounds.width, 5.0f };
    const Rectangle hpFill = { bounds.x, hpY, bounds.width * (hp / GameConfig::PLAYER_MAX_HP), 5.0f };
    DrawRectangleRec(hpBack, Fade(BLACK, 0.5f));
    DrawRectangleRec(hpFill, GREEN);
}

Color Player::GetDrownTint(float progress)
{
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    // De WHITE a azul oscuro (como el tinte de daño de las estructuras) y alfa de 255 a 0.
    const Color drowned = { 40, 60, 120, 255 };
    Color tint = ColorLerp(WHITE, drowned, progress);
    tint.a = static_cast<unsigned char>(255.0f * (1.0f - progress));
    return tint;
}

void Player::RenderDrowning(float progress) const
{
    if (progress >= 1.0f) return;

    const float sink = GameConfig::DROWN_SINK_DISTANCE * (progress < 0.0f ? 0.0f : progress);
    RenderBody({ 0.0f, sink }, GetDrownTint(progress));
}

void Player::RenderAim() const
{
    if (!CanShoot()) return;

    const Vector2 muzzle = GetMuzzle();
    const Color color = (team == Team::Left) ? BLUE : RED;

    DrawLineEx(muzzle, aimPoint, 2.0f, Fade(color, 0.7f));
    DrawCircleV(aimPoint, 5.0f, Fade(color, 0.9f));

    const Weapon currentWeapon(selectedItem);
    const WeaponStats& stats = currentWeapon.GetStats();

    const char* label = nullptr;
    if (stats.fixedSpeed > 0.0f)
    {
        label = TextFormat("%.0f deg | velocidad fija", aimAngleDeg);
    }
    else
    {
        label = TextFormat("%.0f deg | power %.0f", aimAngleDeg, aimPower);
    }

    DrawText(label, static_cast<int>(aimPoint.x) + 10, static_cast<int>(aimPoint.y) - 10, 18, DARKGRAY);
}

void Player::RenderTrajectory(float groundY,
                              const std::function<bool(Vector2, Vector2)>& isBlocked) const
{
    if (!CanShoot()) return;

    const ShotData shot = BuildShot();
    Vector2 positionStep = shot.origin;
    Vector2 velocityStep = shot.velocity;

    for (int i = 0; i < GameConfig::TRAJECTORY_POINTS; ++i)
    {
        const Vector2 previousStep = positionStep;
        positionStep = StepShot(positionStep, velocityStep, GameConfig::TRAJECTORY_STEP, shot.gravity);

        if (positionStep.y > groundY || positionStep.x < 0.0f ||
            positionStep.x > static_cast<float>(GetScreenWidth()))
        {
            break;
        }

        if (isBlocked && isBlocked(previousStep, positionStep)) break;

        const float fade = 1.0f - static_cast<float>(i) / static_cast<float>(GameConfig::TRAJECTORY_POINTS);
        DrawCircleV(positionStep, static_cast<float>(GameConfig::TRAJECTORY_DOT_RADIUS),
                    Fade(YELLOW, 0.3f + 0.5f * fade));
    }
}
