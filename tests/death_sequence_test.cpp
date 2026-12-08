// Prueba la secuencia de muertes: las muertes por agua (ahogamiento) duran
// DROWN_DURATION y exponen su progreso; las demás siguen explotando como antes.
#include <DeathSequence.hpp>
#include <GameTypes.hpp>
#include <cassert>
#include <cmath>
#include <iostream>

static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

int main()
{
    // Ahogamiento: tras el mensaje empieza el efecto y su progreso va de 0 a 1.
    {
        DeathSequence sequence;
        sequence.Start({ { Player::Team::Left, 0, true } });

        assert(sequence.IsActive());
        assert(sequence.DrownProgress(0) < 0.0f);      // aún se muestra el mensaje
        assert(!sequence.HasExploded(0));

        assert(sequence.Update(GameConfig::DEATH_MESSAGE_DURATION));   // empieza a ahogarse
        assert(sequence.Current().drowned);
        assert(Near(sequence.DrownProgress(0), 0.0f));
        assert(sequence.DrownProgress(1) < 0.0f);      // otro jugador no se ahoga

        assert(!sequence.Update(GameConfig::DROWN_DURATION * 0.5f));
        assert(Near(sequence.DrownProgress(0), 0.5f));
        assert(sequence.IsActive());

        assert(!sequence.Update(GameConfig::DROWN_DURATION * 0.5f));
        assert(!sequence.IsActive());
        assert(sequence.DrownProgress(0) < 0.0f);
        assert(sequence.HasExploded(0));               // ya no se dibuja
    }

    // Muerte normal: espera de explosión de siempre y sin progreso de ahogamiento.
    {
        DeathSequence sequence;
        sequence.Start({ { Player::Team::Right, 2 } });

        assert(sequence.Update(GameConfig::DEATH_MESSAGE_DURATION));
        assert(!sequence.Current().drowned);
        assert(sequence.DrownProgress(2) < 0.0f);
        assert(sequence.HasExploded(2));

        assert(!sequence.Update(GameConfig::DEATH_EXPLOSION_WAIT));
        assert(!sequence.IsActive());
    }

    // Mezcla: un ahogado añadido a una secuencia en curso se procesa después.
    {
        DeathSequence sequence;
        sequence.Start({ { Player::Team::Right, 1 } });
        sequence.Add({ Player::Team::Left, 3, true });

        sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);
        sequence.Update(GameConfig::DEATH_EXPLOSION_WAIT);
        assert(sequence.IsActive());
        assert(sequence.DrownProgress(3) < 0.0f);

        assert(sequence.Update(GameConfig::DEATH_MESSAGE_DURATION));
        assert(Near(sequence.DrownProgress(3), 0.0f));
        sequence.Update(GameConfig::DROWN_DURATION);
        assert(!sequence.IsActive());
    }

    std::cout << "PASS: death sequence with drowning\n";
    return 0;
}
