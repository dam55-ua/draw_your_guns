#define BOOST_TEST_MODULE Inventory
#include <boost/test/unit_test.hpp>

#include <Inventory.hpp>

// Tolerancias para comparar float: absoluta para el 0 y en % para el resto.
constexpr float NEAR_ZERO = 0.001f;
constexpr float TOLERANCE_PERCENT = 0.1f;

// Inventario con los recursos iniciales: 1 bazooka, 2 granadas y el depósito
// del jetpack lleno (100) en cada equipo.
struct InventoryFixture {
    Inventory inventory;
    InventoryFixture() { inventory.Reset(); }

    void UseAllGrenades(int team) {
        inventory.Consume(Item::Grenade, team);
        inventory.Consume(Item::Grenade, team);
    }
};

BOOST_FIXTURE_TEST_SUITE(Municion, InventoryFixture)

BOOST_AUTO_TEST_CASE(consumir_gasta_una_unidad_solo_del_equipo_indicado) {
    inventory.Consume(Item::Grenade, 0);

    BOOST_TEST(inventory.GetAmount(Item::Grenade, 0) == 1);
    BOOST_TEST(inventory.GetAmount(Item::Grenade, 1) == 2);
}

BOOST_AUTO_TEST_CASE(la_municion_nunca_es_negativa) {
    UseAllGrenades(0);

    inventory.Consume(Item::Grenade, 0);

    BOOST_TEST(inventory.GetAmount(Item::Grenade, 0) == 0);
}

BOOST_AUTO_TEST_CASE(las_armas_infinitas_no_se_gastan) {
    inventory.Consume(Item::Pistol, 0);

    BOOST_TEST(ItemIsInfinite(Item::Pistol));
    BOOST_TEST(inventory.GetAmount(Item::Pistol, 0) == -1);   // -1 = infinita
}

BOOST_AUTO_TEST_CASE(no_se_repone_si_no_toca_en_esa_ronda) {
    UseAllGrenades(0);

    inventory.Replenish(4);

    BOOST_TEST(inventory.GetAmount(Item::Grenade, 0) == 0);
}

BOOST_AUTO_TEST_CASE(cada_cinco_rondas_se_repone_el_minimo_sin_acumular) {
    UseAllGrenades(0);

    inventory.Replenish(5);

    BOOST_TEST(inventory.GetAmount(Item::Grenade, 0) == 1);
    BOOST_TEST(inventory.GetAmount(Item::Grenade, 1) == 2);
}

BOOST_AUTO_TEST_CASE(reset_devuelve_la_municion_inicial) {
    inventory.Consume(Item::Bazooka, 1);
    inventory.Consume(Item::Grenade, 0);

    inventory.Reset();

    BOOST_TEST(inventory.GetAmount(Item::Bazooka, 1) == 1);
    BOOST_TEST(inventory.GetAmount(Item::Grenade, 0) == 2);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(Combustible, InventoryFixture)

BOOST_AUTO_TEST_CASE(gastar_combustible_solo_afecta_al_equipo_indicado) {
    inventory.ConsumeJetpackFuel(1, 25.5f);

    BOOST_CHECK_CLOSE(inventory.GetJetpackFuel(1), 74.5f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(inventory.GetJetpackFuel(0), 100.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(el_combustible_nunca_es_negativo) {
    inventory.ConsumeJetpackFuel(1, 120.0f);

    BOOST_CHECK_SMALL(inventory.GetJetpackFuel(1), NEAR_ZERO);
}

BOOST_AUTO_TEST_CASE(una_recarga_negativa_no_cambia_nada) {
    inventory.ConsumeJetpackFuel(1, 25.5f);

    inventory.RefillJetpackFuel(1, -5.0f);

    BOOST_CHECK_CLOSE(inventory.GetJetpackFuel(1), 74.5f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(la_recarga_no_pasa_del_deposito_lleno) {
    inventory.ConsumeJetpackFuel(1, 50.0f);

    inventory.RefillJetpackFuel(1, 120.0f);

    BOOST_CHECK_CLOSE(inventory.GetJetpackFuel(1), 100.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(reset_llena_el_deposito) {
    inventory.ConsumeJetpackFuel(0, 60.0f);

    inventory.Reset();

    BOOST_CHECK_CLOSE(inventory.GetJetpackFuel(0), 100.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_SUITE_END()
