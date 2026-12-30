#define BOOST_TEST_MODULE MapDestruction
#include <boost/test/unit_test.hpp>

#include "HiddenWindow.hpp"
#include <Map.hpp>

BOOST_TEST_GLOBAL_FIXTURE(HiddenWindow);

// Mapa nuevo para cada caso. Los impactos se hacen bajo la base plana, donde
// la altura no depende de la generación aleatoria.
struct MapFixture {
    Map map{ HiddenWindow::WIDTH, HiddenWindow::HEIGHT };
    Vector2 center = {};

    MapFixture() {
        map.generateTerrain();
        const Rectangle base = map.getSpawnBases().front().getBase();
        center = { base.x + base.width / 2, base.y + 30 };
    }

    // Indica si es sólido el píxel desplazado (dx, dy) desde el centro.
    bool Solid(float dx, float dy) const {
        return map.checkCollision({ center.x + dx, center.y + dy, 1, 1 });
    }
};

BOOST_FIXTURE_TEST_SUITE(Destruccion, MapFixture)

BOOST_AUTO_TEST_CASE(el_terreno_bajo_la_base_empieza_solido) {
    BOOST_TEST(Solid(0, 0));
    BOOST_TEST(map.checkCollisionProjectile(center, 2));
}

BOOST_AUTO_TEST_CASE(un_radio_no_positivo_no_destruye_nada) {
    map.destroyTerrainAt(center, 0);
    map.destroyTerrainAt(center, -5);

    BOOST_TEST(Solid(0, 0));
}

BOOST_AUTO_TEST_CASE(el_hueco_es_un_circulo_que_incluye_su_borde) {
    map.destroyTerrainAt(center, 10);

    BOOST_TEST(!Solid(0, 0));
    BOOST_TEST(!Solid(6, 8));
    BOOST_TEST(!Solid(-10, 0));
    // Fuera del círculo, también en las esquinas de su cuadrado, no cambia nada.
    BOOST_TEST(Solid(8, 8));
    BOOST_TEST(Solid(11, 0));
}

BOOST_AUTO_TEST_CASE(un_proyectil_solo_choca_si_llega_al_borde_del_hueco) {
    map.destroyTerrainAt(center, 10);

    BOOST_TEST(!map.checkCollisionProjectile(center, 2));
    BOOST_TEST(map.checkCollisionProjectile(center, 12));
}

BOOST_AUTO_TEST_CASE(el_suelo_baja_hasta_el_fondo_del_hueco) {
    map.destroyTerrainAt(center, 10);

    BOOST_TEST(map.getGroundYAt(center.x, center.y) == static_cast<int>(center.y) + 11);
}

BOOST_AUTO_TEST_CASE(repetir_el_impacto_no_amplia_el_hueco) {
    map.destroyTerrainAt(center, 10);

    map.destroyTerrainAt(center, 10);

    BOOST_TEST(Solid(11, 0));
}

BOOST_AUTO_TEST_CASE(dos_impactos_solapados_unen_sus_huecos) {
    map.destroyTerrainAt(center, 10);

    map.destroyTerrainAt({ center.x + 8, center.y }, 5);

    BOOST_TEST(!Solid(0, 0));
    BOOST_TEST(!Solid(11, 0));
    BOOST_TEST(Solid(14, 0));
}

BOOST_AUTO_TEST_SUITE_END()
