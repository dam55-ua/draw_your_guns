// Prueba la secuencia de muertes: las muertes por agua (ahogamiento) duran
// DROWN_DURATION y exponen su progreso; las demás explotan.
#define BOOST_TEST_MODULE DeathSequence
#include <boost/test/unit_test.hpp>

#include <DeathSequence.hpp>
#include <GameTypes.hpp>

// Tolerancias para comparar float: absoluta para el 0 y en % para el resto.
constexpr float NEAR_ZERO = 0.001f;
constexpr float TOLERANCE_PERCENT = 0.1f;

// Muere ahogado el jugador 0 y se está mostrando el mensaje.
struct DrownFixture {
    DeathSequence sequence;
    DrownFixture() { sequence.Start({ { Player::Team::Left, 0, true } }); }
};

BOOST_FIXTURE_TEST_SUITE(Ahogamiento, DrownFixture)

BOOST_AUTO_TEST_CASE(durante_el_mensaje_aun_no_se_ahoga) {
    BOOST_TEST(sequence.IsActive());
    BOOST_TEST(sequence.DrownProgress(0) < 0.0f);
    BOOST_TEST(!sequence.HasExploded(0));
}

BOOST_AUTO_TEST_CASE(tras_el_mensaje_empieza_a_ahogarse) {
    const bool started = sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    BOOST_TEST(started);
    BOOST_TEST(sequence.Current().drowned);
    BOOST_CHECK_SMALL(sequence.DrownProgress(0), NEAR_ZERO);
}

BOOST_AUTO_TEST_CASE(los_demas_jugadores_no_se_ahogan) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    BOOST_TEST(sequence.DrownProgress(1) < 0.0f);
}

BOOST_AUTO_TEST_CASE(a_mitad_de_la_duracion_el_progreso_es_la_mitad) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    const bool started = sequence.Update(GameConfig::DROWN_DURATION * 0.5f);

    BOOST_TEST(!started);
    BOOST_CHECK_CLOSE(sequence.DrownProgress(0), 0.5f, TOLERANCE_PERCENT);
    BOOST_TEST(sequence.IsActive());
}

BOOST_AUTO_TEST_CASE(al_terminar_la_secuencia_acaba_y_el_jugador_ya_no_se_dibuja) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    const bool started = sequence.Update(GameConfig::DROWN_DURATION);

    BOOST_TEST(!started);
    BOOST_TEST(!sequence.IsActive());
    BOOST_TEST(sequence.DrownProgress(0) < 0.0f);
    BOOST_TEST(sequence.HasExploded(0));
}

BOOST_AUTO_TEST_SUITE_END()

// Muere el jugador 2 sin ahogarse y se está mostrando el mensaje.
struct ExplosionFixture {
    DeathSequence sequence;
    ExplosionFixture() { sequence.Start({ { Player::Team::Right, 2 } }); }
};

BOOST_FIXTURE_TEST_SUITE(Explosion, ExplosionFixture)

BOOST_AUTO_TEST_CASE(tras_el_mensaje_explota_sin_ahogarse) {
    const bool started = sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    BOOST_TEST(started);
    BOOST_TEST(!sequence.Current().drowned);
    BOOST_TEST(sequence.HasExploded(2));
    BOOST_TEST(sequence.DrownProgress(2) < 0.0f);
}

BOOST_AUTO_TEST_CASE(la_secuencia_acaba_tras_la_espera_de_la_explosion) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    const bool started = sequence.Update(GameConfig::DEATH_EXPLOSION_WAIT);

    BOOST_TEST(!started);
    BOOST_TEST(!sequence.IsActive());
}

BOOST_AUTO_TEST_SUITE_END()

// Explota el jugador 1 y, con la secuencia en curso, se ahoga el 3.
struct MixedFixture {
    DeathSequence sequence;
    MixedFixture() {
        sequence.Start({ { Player::Team::Right, 1 } });
        sequence.Add({ Player::Team::Left, 3, true });
    }
};

BOOST_FIXTURE_TEST_SUITE(VariasMuertes, MixedFixture)

BOOST_AUTO_TEST_CASE(la_segunda_muerte_espera_a_que_termine_la_primera) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);
    sequence.Update(GameConfig::DEATH_EXPLOSION_WAIT);

    BOOST_TEST(sequence.IsActive());
    BOOST_TEST(sequence.Current().playerIndex == 3);
    BOOST_TEST(sequence.DrownProgress(3) < 0.0f);   // aún se muestra su mensaje
}

BOOST_AUTO_TEST_CASE(la_segunda_muerte_se_procesa_entera) {
    sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);
    sequence.Update(GameConfig::DEATH_EXPLOSION_WAIT);

    const bool started = sequence.Update(GameConfig::DEATH_MESSAGE_DURATION);

    BOOST_TEST(started);
    BOOST_CHECK_SMALL(sequence.DrownProgress(3), NEAR_ZERO);

    sequence.Update(GameConfig::DROWN_DURATION);

    BOOST_TEST(!sequence.IsActive());
}

BOOST_AUTO_TEST_SUITE_END()
