#define BOOST_TEST_MODULE UfoEvent
#include <boost/test/unit_test.hpp>

#include "GameFixture.hpp"
#include <UfoEvent.hpp>

BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);

BOOST_AUTO_TEST_SUITE(Rondas)

BOOST_AUTO_TEST_CASE(por_defecto_empieza_solo_en_la_6) {
    const UfoEvent event;

    BOOST_TEST(!event.ShouldStart(5));
    BOOST_TEST(event.ShouldStart(6));
    BOOST_TEST(!event.ShouldStart(7));
}

BOOST_AUTO_TEST_CASE(la_ronda_inicial_se_puede_cambiar) {
    const UfoEvent event(2);

    BOOST_TEST(event.ShouldStart(2));
    BOOST_TEST(!event.ShouldStart(6));
}

BOOST_AUTO_TEST_CASE(una_ronda_no_valida_se_cambia_por_1) {
    const UfoEvent event(0);

    BOOST_TEST(event.ShouldStart(1));
}

BOOST_AUTO_TEST_SUITE_END()

// Partida con un ovni configurado para la ronda 2.
struct UfoFixture : GameFixture {
    UfoEvent event{ 2 };
};

BOOST_FIXTURE_TEST_SUITE(Visita, UfoFixture)

BOOST_AUTO_TEST_CASE(no_empieza_fuera_de_su_ronda) {
    event.Start(game, 1);

    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_CASE(el_rayo_destruye_el_terreno_a_los_2_5_segundos) {
    const Vector2 target = game.GetUfoTarget();
    event.Start(game, 2);

    event.Update(game, 2.4f);
    BOOST_TEST(game.AirstrikeHits(target));    // aún hay terreno

    event.Update(game, 0.2f);
    BOOST_TEST(!game.AirstrikeHits(target));
}

BOOST_AUTO_TEST_CASE(termina_a_los_5_segundos) {
    event.Start(game, 2);
    BOOST_REQUIRE(event.IsActive());

    for (int i = 0; i < 290; ++i) PlayFrame(event);   // 4,8 s
    BOOST_TEST(event.IsActive());

    for (int i = 0; i < 20; ++i) PlayFrame(event);    // 5,2 s
    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_SUITE_END()
