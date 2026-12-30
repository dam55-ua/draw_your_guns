#define BOOST_TEST_MODULE PlayerTerrainCollision
#include <boost/test/unit_test.hpp>

#include "HiddenWindow.hpp"
#include <Map.hpp>
#include <Player.hpp>

#include <algorithm>

BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);

constexpr float DT = 1.0f / 60.0f;
constexpr int ONE_SECOND = 60;   // en fotogramas
constexpr float TOLERANCE_PERCENT = 0.1f;

// Mapa con una base ancha: es plana aunque cambie el resto del mapa.
struct TerrainFixture {
    Map map{ HiddenWindow::WIDTH, HiddenWindow::HEIGHT, WideBase() };
    float surface = 0.0f;

    TerrainFixture() {
        map.generateTerrain();
        surface = map.getSpawnBases().front().getBase().y;
    }

    static MapConfig WideBase() {
        MapConfig config;
        config.baseWidthPercent = 25;
        return config;
    }

    // Avanza un fotograma. El jugador nunca debe quedar metido en el terreno.
    void Step(Player& player) {
        const Vector2 feet = player.GetPosition();
        player.Update(DT, static_cast<float>(map.getGroundYAt(feet.x, feet.y)), map);
        BOOST_TEST(!map.checkCollision(player.GetBounds()));
    }

    void WalkRight(Player& player) {
        player.Move(1.0f, DT, 0.0f, static_cast<float>(HiddenWindow::WIDTH), map);
    }
};

// Jugador de pie sobre la superficie.
struct SurfaceFixture : TerrainFixture {
    Player player{ Player::Team::Left, { 100.0f, surface } };
    SurfaceFixture() { player.ResetTurn(); }
};

BOOST_FIXTURE_TEST_SUITE(Superficie, SurfaceFixture)

BOOST_AUTO_TEST_CASE(andar_por_terreno_plano_no_cambia_la_altura) {
    WalkRight(player);
    Step(player);

    BOOST_TEST(player.GetPosition().x > 100.0f);
    BOOST_CHECK_CLOSE(player.GetPosition().y, surface, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(al_saltar_se_despega_del_suelo) {
    player.Jump();
    Step(player);

    BOOST_TEST(player.GetPosition().y < surface);
}

BOOST_AUTO_TEST_CASE(tras_el_salto_vuelve_a_la_superficie) {
    player.Jump();
    for (int i = 0; i <= ONE_SECOND; ++i) Step(player);

    BOOST_CHECK_CLOSE(player.GetPosition().y, surface, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_SUITE_END()

// Jugador en el centro de una cavidad bajo una capa de terreno intacta.
struct CavityFixture : TerrainFixture {
    static constexpr float RADIUS = 50.0f;
    const Vector2 center = { 100.0f, surface + 80.0f };
    Player player{ Player::Team::Left,
                   { center.x, center.y + GameConfig::PLAYER_HEIGHT / 2 } };

    CavityFixture() {
        map.destroyTerrainAt(center, RADIUS);
        player.ResetTurn();
    }
};

BOOST_FIXTURE_TEST_SUITE(Cavidad, CavityFixture)

BOOST_AUTO_TEST_CASE(al_andar_cae_y_no_atraviesa_la_pared) {
    for (int i = 0; i < ONE_SECOND; ++i) {
        WalkRight(player);
        Step(player);
    }

    BOOST_TEST(player.GetPosition().x > center.x);
    BOOST_TEST(player.GetPosition().x < center.x + RADIUS);
    BOOST_TEST(player.GetPosition().y > center.y);
}

BOOST_AUTO_TEST_CASE(el_salto_no_atraviesa_el_techo) {
    const float start = player.GetBounds().y;
    float highest = start;

    player.Jump();
    for (int i = 0; i < ONE_SECOND; ++i) {
        Step(player);
        highest = std::min(highest, player.GetBounds().y);
    }

    BOOST_TEST(highest < start);
    BOOST_TEST(highest >= center.y - RADIUS);
}

BOOST_AUTO_TEST_CASE(el_jetpack_no_atraviesa_el_techo) {
    const float start = player.GetBounds().y;
    float highest = start;

    for (int i = 0; i < ONE_SECOND; ++i) {
        player.Thrust();
        Step(player);
        highest = std::min(highest, player.GetBounds().y);
    }

    BOOST_TEST(highest < start);
    BOOST_TEST(highest >= center.y - RADIUS);
}

BOOST_AUTO_TEST_SUITE_END()
