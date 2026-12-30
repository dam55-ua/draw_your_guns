#define BOOST_TEST_MODULE WaterRiseEvent
#include <boost/test/unit_test.hpp>

#include "GameFixture.hpp"
#include <Map.hpp>
#include <WaterRiseEvent.hpp>

BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);

// Tolerancias para comparar float: absoluta para el 0 y en % para el resto.
constexpr float NEAR_ZERO = 0.001f;
constexpr float TOLERANCE_PERCENT = 0.1f;

BOOST_AUTO_TEST_SUITE(Rondas)

BOOST_AUTO_TEST_CASE(por_defecto_empieza_en_la_17) {
    const WaterRiseEvent event;

    BOOST_TEST(!event.ShouldStart(16));
    BOOST_TEST(event.ShouldStart(17));
}

BOOST_AUTO_TEST_CASE(desde_la_ronda_inicial_empieza_en_todas) {
    const WaterRiseEvent event(3);

    BOOST_TEST(!event.ShouldStart(2));
    BOOST_TEST(event.ShouldStart(3));
    BOOST_TEST(event.ShouldStart(4));
}

BOOST_AUTO_TEST_CASE(una_ronda_no_valida_se_cambia_por_1) {
    const WaterRiseEvent event(0);

    BOOST_TEST(event.ShouldStart(1));
}

BOOST_AUTO_TEST_SUITE_END()

struct WaterFixture {
    Map map{ HiddenWindow::WIDTH, HiddenWindow::HEIGHT };
    const int initialTop = map.getWaterTopY();
};

BOOST_FIXTURE_TEST_SUITE(NivelDelAgua, WaterFixture)

BOOST_AUTO_TEST_CASE(antes_de_la_ronda_inicial_no_sube) {
    BOOST_CHECK_SMALL(map.waterRiseForRound(2, 3), NEAR_ZERO);
}

// Un 0,25 % de la altura (1,75 px) por cada ronda transcurrida.
BOOST_AUTO_TEST_CASE(cada_ronda_sube_mas) {
    BOOST_CHECK_CLOSE(map.waterRiseForRound(3, 3), 1.75f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(map.waterRiseForRound(4, 3), 3.5f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(el_agua_sube_los_pixeles_indicados) {
    map.raiseWater(10);

    BOOST_TEST(map.getWaterTopY() == initialTop - 10);
}

BOOST_AUTO_TEST_CASE(el_agua_no_pasa_del_borde_superior) {
    map.raiseWater(10000);

    BOOST_TEST(map.getWaterTopY() == 0);
}

BOOST_AUTO_TEST_SUITE_END()

// Partida con la subida del agua configurada desde la ronda 3.
struct WaterRiseFixture : GameFixture {
    WaterRiseEvent event{ 3 };
};

BOOST_FIXTURE_TEST_SUITE(Subida, WaterRiseFixture)

BOOST_AUTO_TEST_CASE(no_empieza_antes_de_su_ronda) {
    event.Start(game, 2);

    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_CASE(el_agua_sube_poco_a_poco_hasta_terminar) {
    event.Start(game, 3);
    BOOST_REQUIRE(event.IsActive());

    event.Update(game, 0.01f);
    BOOST_TEST(event.IsActive());

    event.Update(game, 1.0f);
    BOOST_TEST(!event.IsActive());
}

BOOST_AUTO_TEST_CASE(al_terminar_el_agua_de_la_partida_ha_subido) {
    const Map reference(HiddenWindow::WIDTH, HiddenWindow::HEIGHT);
    const Vector2 aboveWater = { 500.0f, static_cast<float>(reference.getWaterTopY() - 1) };
    BOOST_REQUIRE(!game.AirstrikeHitsWater(aboveWater));

    event.Start(game, 3);
    event.Update(game, 1.0f);

    BOOST_TEST(game.AirstrikeHitsWater(aboveWater));
}

BOOST_AUTO_TEST_SUITE_END()
