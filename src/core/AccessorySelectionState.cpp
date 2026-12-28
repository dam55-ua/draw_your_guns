#include <AccessorySelectionState.hpp>
#include <EventSelectionState.hpp>
#include <MainGameState.hpp>
#include <StateMachine.hpp>
#include <MenuBackground.hpp>
#include <ResourceManager.hpp>
#include <AudioManager.hpp>
#include <raylib.h>
#include <memory>

namespace
{
    // Coordenadas del lienzo de diseño (1280x720).
    const float PANEL_Y = 100.0f;
    const float PANEL_WIDTH = 560.0f;
    const float PANEL_HEIGHT = 580.0f;
    const float LEFT_PANEL_X = 60.0f;
    const float RIGHT_PANEL_X = 660.0f;

    // Posiciones dentro del panel.
    const float FEET_Y = 380.0f;        // pies del jugador previsualizado
    const float PREVIEW_ZOOM = 4.0f;    // el sprite del jugador se ve 4 veces más grande
    const float BOX_Y = 400.0f;
    const float BOX_HEIGHT = 60.0f;
    const float ARROW_SIZE = 60.0f;
    const float CONFIRM_Y = 474.0f;
    const float CONFIRM_WIDTH = 300.0f;
    const float CONFIRM_HEIGHT = 70.0f;
    const float HINT_Y = 548.0f;

    // Pausa tras confirmar los dos equipos, para que se vea la selección final.
    const float START_DELAY = 0.8f;

    const int ACCESSORY_COUNT = static_cast<int>(Accessory::Count);

    const Color TEXT_DARK = { 46, 19, 5, 255 };
    const Color BOX_FILL = { 255, 244, 224, 255 };
    const Color READY_COLOR = { 46, 170, 70, 255 };

    Color TeamColor(Player::Team team) { return team == Player::Team::Left ? BLUE : RED; }
}

AccessorySelectionState::TeamPicker AccessorySelectionState::MakePicker(Player::Team team, Keys keys, float panelX)
{
    const float boxX = panelX + 10.0f + ARROW_SIZE + 10.0f;
    const float boxWidth = PANEL_WIDTH - 2.0f * (10.0f + ARROW_SIZE + 10.0f);

    TeamPicker picker{
        team,
        Player(team, { 0.0f, 0.0f }),
        keys,
        0,
        false,
        MenuButton("<", { panelX + 10.0f, PANEL_Y + BOX_Y, ARROW_SIZE, ARROW_SIZE }),
        MenuButton(">", { boxX + boxWidth + 10.0f, PANEL_Y + BOX_Y, ARROW_SIZE, ARROW_SIZE }),
        MenuButton("CONFIRMAR", { panelX + (PANEL_WIDTH - CONFIRM_WIDTH) * 0.5f, PANEL_Y + CONFIRM_Y,
                                  CONFIRM_WIDTH, CONFIRM_HEIGHT }),
        { panelX, PANEL_Y, PANEL_WIDTH, PANEL_HEIGHT }
    };
    return picker;
}

AccessorySelectionState::AccessorySelectionState(MapEventConfig config)
    : config(config),
      pickers{ MakePicker(Player::Team::Left,  { KEY_A, KEY_D, KEY_SPACE }, LEFT_PANEL_X),
               MakePicker(Player::Team::Right, { KEY_LEFT, KEY_RIGHT, KEY_ENTER }, RIGHT_PANEL_X) }
{
}

void AccessorySelectionState::init()
{
    font = ResourceManager::Get().GetFont("assets/fonts/LilitaOne-Regular.ttf", 128);
    layout.Update();

    for (int i = 0; i < ACCESSORY_COUNT; ++i)
    {
        const char* file = GetAccessoryFile(static_cast<Accessory>(i));
        if (file != nullptr) ResourceManager::Get().GetTexture(file);
    }

    startTimer = 0.0f;
}

void AccessorySelectionState::ChangeAccessory(TeamPicker& picker, int step)
{
    if (picker.confirmed) return;

    picker.index = (picker.index + step + ACCESSORY_COUNT) % ACCESSORY_COUNT;
    picker.preview.SetAccessory(static_cast<Accessory>(picker.index));
    AudioManager::Get().PlaySfx("ui/accessory_select.wav");
}

void AccessorySelectionState::ToggleConfirm(TeamPicker& picker)
{
    // Se puede deshacer la confirmación mientras el otro equipo no haya confirmado.
    if (AllConfirmed()) return;

    picker.confirmed = !picker.confirmed;
    picker.confirmButton.SetLabel(picker.confirmed ? "LISTO" : "CONFIRMAR");

    if (AllConfirmed())        AudioManager::Get().PlaySfx("ui/start_match.wav");
    else if (picker.confirmed) AudioManager::Get().PlaySfx("ui/confirm.wav");
    else                       AudioManager::Get().PlaySfx("ui/back.wav");
}

bool AccessorySelectionState::AllConfirmed() const
{
    for (const TeamPicker& picker : pickers)
        if (!picker.confirmed) return false;
    return true;
}

void AccessorySelectionState::handleInput()
{
    if (IsKeyPressed(KEY_ESCAPE))
    {
        AudioManager::Get().PlaySfx("ui/back.wav");
        state_machine->add_state(std::make_unique<EventSelectionState>(config), true);
        return;
    }

    for (TeamPicker& picker : pickers)
    {
        if (IsKeyPressed(picker.keys.previous)) ChangeAccessory(picker, -1);
        if (IsKeyPressed(picker.keys.next))     ChangeAccessory(picker, +1);
        if (IsKeyPressed(picker.keys.confirm))  ToggleConfirm(picker);
    }
}

void AccessorySelectionState::update(float deltaTime)
{
    layout.Update();

    for (TeamPicker& picker : pickers)
    {
        picker.preview.UpdateAnimation(deltaTime);   // animación de reposo

        if (!picker.confirmed)   // al confirmar, las flechas se ocultan
        {
            if (picker.previousButton.Update(layout, false, false)) ChangeAccessory(picker, -1);
            if (picker.nextButton.Update(layout, false, false))     ChangeAccessory(picker, +1);
        }
        if (picker.confirmButton.Update(layout, picker.confirmed, false)) ToggleConfirm(picker);
    }

    if (!AllConfirmed()) return;

    startTimer += deltaTime;
    if (startTimer >= START_DELAY)
    {
        const TeamAccessories accessories{ static_cast<Accessory>(pickers[0].index),
                                           static_cast<Accessory>(pickers[1].index) };
        state_machine->add_state(std::make_unique<MainGameState>(config, accessories), true);
    }
}

void AccessorySelectionState::DrawCenteredText(const char* text, float centerX, float y, float size, Color color) const
{
    const float scaledSize = layout.ScaleValue(size);
    const float spacing = layout.ScaleValue(1.0f);
    const Vector2 textSize = MeasureTextEx(font, text, scaledSize, spacing);
    const Vector2 position = layout.Point(centerX, y);
    DrawTextEx(font, text, { position.x - textSize.x * 0.5f, position.y }, scaledSize, spacing, color);
}

void AccessorySelectionState::DrawPreview(const TeamPicker& picker) const
{
    const Vector2 feet = layout.Point(picker.panel.x + picker.panel.width * 0.5f, picker.panel.y + FEET_Y);

    // Sombra bajo los pies.
    DrawEllipse(static_cast<int>(feet.x), static_cast<int>(feet.y),
                layout.ScaleValue(80.0f), layout.ScaleValue(14.0f), Fade(BLACK, 0.25f));

    // El jugador está en (0, 0): la cámara lo lleva al panel y lo amplía.
    Camera2D camera = {};
    camera.offset = feet;
    camera.target = { 0.0f, 0.0f };
    camera.zoom = PREVIEW_ZOOM * layout.GetScale();

    BeginMode2D(camera);
    picker.preview.RenderCharacter();
    EndMode2D();
}

void AccessorySelectionState::DrawPanel(const TeamPicker& picker) const
{
    const Color teamColor = TeamColor(picker.team);
    const Color borderColor = picker.confirmed ? READY_COLOR : teamColor;
    const Rectangle panel = layout.Rect(picker.panel.x, picker.panel.y, picker.panel.width, picker.panel.height);
    const float centerX = picker.panel.x + picker.panel.width * 0.5f;

    DrawRectangleRounded(panel, 0.08f, 8, Fade(WHITE, 0.35f));
    DrawRectangleRoundedLinesEx(panel, 0.08f, 8, layout.ScaleValue(6.0f), borderColor);

    DrawCenteredText(picker.team == Player::Team::Left ? "EQUIPO AZUL" : "EQUIPO ROJO",
                     centerX, picker.panel.y + 18.0f, 44.0f, teamColor);

    DrawPreview(picker);

    // Recuadro con el nombre del accesorio, entre las dos flechas.
    const float boxX = picker.panel.x + 10.0f + ARROW_SIZE + 10.0f;
    const float boxWidth = picker.panel.width - 2.0f * (10.0f + ARROW_SIZE + 10.0f);
    const Rectangle box = layout.Rect(boxX, picker.panel.y + BOX_Y, boxWidth, BOX_HEIGHT);
    DrawRectangleRounded(box, 0.3f, 8, BOX_FILL);
    DrawRectangleRoundedLinesEx(box, 0.3f, 8, layout.ScaleValue(4.0f), TEXT_DARK);

    const char* label = TextFormat("Accesorio: %s", GetAccessoryName(static_cast<Accessory>(picker.index)));
    DrawCenteredText(label, centerX, picker.panel.y + BOX_Y + 14.0f, 30.0f, TEXT_DARK);

    if (!picker.confirmed)
    {
        picker.previousButton.Draw(layout, font);
        picker.nextButton.Draw(layout, font);
    }
    picker.confirmButton.Draw(layout, font);

    const char* hint = (picker.team == Player::Team::Left) ? "A / D: cambiar   ESPACIO: confirmar"
                                                           : "Flechas: cambiar   ENTER: confirmar";
    DrawCenteredText(hint, centerX, picker.panel.y + HINT_Y, 20.0f, TEXT_DARK);
}

void AccessorySelectionState::render()
{
    BeginDrawing();

        DrawMenuBackground();
        DrawCenteredText("ELIGE TU ACCESORIO", 640.0f, 22.0f, 60.0f, TEXT_DARK);

        for (const TeamPicker& picker : pickers)
            DrawPanel(picker);

        if (AllConfirmed())
            DrawCenteredText("EMPIEZA LA PARTIDA...", 640.0f, 686.0f, 26.0f, READY_COLOR);
        else
            DrawCenteredText("ESC: volver", 640.0f, 690.0f, 20.0f, TEXT_DARK);

    EndDrawing();
}
