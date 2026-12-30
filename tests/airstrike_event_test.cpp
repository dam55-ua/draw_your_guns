#define BOOST_TEST_MODULE AirstrikeEvent
#include <boost/test/unit_test.hpp>

#include "GameFixture.hpp"
#include <AirstrikeEvent.hpp>

BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);

BOOST_AUTO_TEST_SUITE(Rondas)

BOOST_AUTO_TEST_CASE(por_defecto_empieza_en_la_20_y_se_repite_cada_3) {
    const AirstrikeEvent event;

    BOOST_TEST(!event.ShouldStart(19));
    BOOST_TEST(event.ShouldStart(20));
    BOOST_TEST(!event.ShouldStart(21));
    BOOST_TEST(event.ShouldStart(23));
    BOOST_TEST(!event.ShouldStart(24));
    BOOST_TEST(event.ShouldStart(26));
}

BOOST_AUTO_TEST_CASE(la_ronda_inicial_y_el_intervalo_se_pueden_cambiar) {
    const AirstrikeEvent event(2, 2);

    BOOST_TEST(!event.ShouldStart(1));
    BOOST_TEST(event.ShouldStart(2));
    BOOST_TEST(!event.ShouldStart(3));
    BOOST_TEST(event.ShouldStart(4));
}

BOOST_AUTO_TEST_CASE(con_intervalo_1_empieza_en_todas_las_rondas) {
    const AirstrikeEvent event(1, 1);

    for (int round = 1; round <= 10; ++round) BOOST_TEST(event.ShouldStart(round));
}

BOOST_AUTO_TEST_CASE(los_valores_no_validos_se_cambian_por_1) {
    const AirstrikeEvent event(0, 0);

    BOOST_TEST(event.ShouldStart(1));
    BOOST_TEST(event.ShouldStart(2));
}

BOOST_AUTO_TEST_SUITE_END()

// Partida con un ataque aéreo configurado para la ronda 2.
struct AirstrikeFixture : GameFixture {
    AirstrikeEvent event{ 2, 2 };
};

BOOST_FIXTURE_TEST_SUITE(Ataque, AirstrikeFixture)

BOOST_AUTO_TEST_CASE(no_empieza_fuera_de_su_ronda) {
    event.Start(game, 1);

    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_CASE(sigue_activo_durante_el_aviso) {
    event.Start(game, 2);

    event.Update(game, 1.0f);

    BOOST_TEST(event.IsActive());
}

BOOST_AUTO_TEST_CASE(termina_cuando_han_caido_todos_los_misiles) {
    constexpr int MAX_FRAMES = 600;   // 10 s, de sobra para el aviso y la caída
    event.Start(game, 2);
    BOOST_REQUIRE(event.IsActive());

    int frames = 0;
    while (event.IsActive() && frames < MAX_FRAMES) {
        PlayFrame(event);
        ++frames;
    }

    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_CASE(los_misiles_detectan_el_agua_del_fondo) {
    BOOST_TEST(game.AirstrikeHitsWater({ 500.0f, 700.0f }));
    BOOST_TEST(!game.AirstrikeHitsWater({ 500.0f, 0.0f }));
}

BOOST_AUTO_TEST_SUITE_END()
