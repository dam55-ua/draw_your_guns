#define BOOST_TEST_MODULE CreditWallet
#include <boost/test/unit_test.hpp>

#include <CreditWallet.hpp>

// Cartera nueva para cada caso, con 30 créditos en cada equipo.
struct WalletFixture {
    CreditWallet wallet;
    WalletFixture() { wallet.Reset(30); }
};

BOOST_FIXTURE_TEST_SUITE(Saldo, WalletFixture)

BOOST_AUTO_TEST_CASE(reset_da_el_saldo_inicial_a_los_dos_equipos) {
    wallet.Reset(50);

    BOOST_TEST(wallet.Get(0) == 50);
    BOOST_TEST(wallet.Get(1) == 50);
}

BOOST_AUTO_TEST_CASE(reset_con_saldo_negativo_lo_deja_en_cero) {
    wallet.Reset(-5);

    BOOST_TEST(wallet.Get(0) == 0);
    BOOST_TEST(wallet.Get(1) == 0);
}

BOOST_AUTO_TEST_CASE(ganar_creditos_solo_afecta_al_equipo_indicado) {
    wallet.Earn(0, 15);

    BOOST_TEST(wallet.Get(0) == 45);
    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_CASE(ganar_cantidades_no_positivas_no_cambia_nada) {
    wallet.Earn(1, 0);
    wallet.Earn(1, -10);

    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_CASE(los_equipos_fuera_de_rango_se_ignoran) {
    wallet.Earn(2, 100);
    wallet.Earn(-1, 100);

    BOOST_TEST(wallet.Get(2) == 0);
    BOOST_TEST(wallet.Get(-1) == 0);
    BOOST_TEST(!wallet.TrySpend(2, 0));
    BOOST_TEST(wallet.Get(0) == 30);
    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(Gasto, WalletFixture)

BOOST_AUTO_TEST_CASE(gastar_con_saldo_descuenta_solo_al_equipo_indicado) {
    const bool spent = wallet.TrySpend(0, 20);

    BOOST_TEST(spent);
    BOOST_TEST(wallet.Get(0) == 10);
    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_CASE(gastar_sin_saldo_suficiente_no_descuenta_nada) {
    const bool spent = wallet.TrySpend(0, 31);

    BOOST_TEST(!spent);
    BOOST_TEST(wallet.Get(0) == 30);
}

BOOST_AUTO_TEST_CASE(se_puede_gastar_justo_todo_el_saldo) {
    const bool spent = wallet.TrySpend(0, 30);

    BOOST_TEST(spent);
    BOOST_TEST(wallet.Get(0) == 0);
    BOOST_TEST(!wallet.TrySpend(0, 1));
}

BOOST_AUTO_TEST_CASE(un_coste_negativo_no_sirve_para_ganar_creditos) {
    const bool spent = wallet.TrySpend(1, -5);

    BOOST_TEST(!spent);
    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_CASE(can_afford_no_modifica_el_saldo) {
    BOOST_TEST(wallet.CanAfford(1, 30));
    BOOST_TEST(!wallet.CanAfford(1, 31));
    BOOST_TEST(wallet.Get(1) == 30);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(NivelesDePotencia)

BOOST_AUTO_TEST_CASE(el_nivel_1_es_gratis) {
    BOOST_TEST(CreditWallet::PowerLevelCost(1, 5) == 0);
}

BOOST_AUTO_TEST_CASE(el_resto_cuesta_nivel_por_coste_base) {
    BOOST_TEST(CreditWallet::PowerLevelCost(2, 5) == 10);
    BOOST_TEST(CreditWallet::PowerLevelCost(3, 5) == 15);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(CreditosPorDanyo)

// Sirve con vida 1 (pruebas) y con vida 100 (juego real).
BOOST_AUTO_TEST_CASE(una_vida_completa_paga_lo_indicado) {
    BOOST_TEST(CreditWallet::CreditsForDamage(1.0f, 1.0f, 30) == 30);
    BOOST_TEST(CreditWallet::CreditsForDamage(100.0f, 100.0f, 30) == 30);
}

BOOST_AUTO_TEST_CASE(un_impacto_parcial_paga_en_proporcion) {
    BOOST_TEST(CreditWallet::CreditsForDamage(50.0f, 100.0f, 30) == 15);
    BOOST_TEST(CreditWallet::CreditsForDamage(15.0f, 100.0f, 30) == 5);   // 4.5 -> 5
}

BOOST_AUTO_TEST_CASE(nunca_paga_mas_que_una_vida_completa) {
    BOOST_TEST(CreditWallet::CreditsForDamage(250.0f, 100.0f, 30) == 30);
}

BOOST_AUTO_TEST_CASE(sin_danyo_no_paga_nada) {
    BOOST_TEST(CreditWallet::CreditsForDamage(0.0f, 100.0f, 30) == 0);
    BOOST_TEST(CreditWallet::CreditsForDamage(-5.0f, 100.0f, 30) == 0);
}

// Varios perdigones sobre el mismo enemigo se pagan por diferencia sobre el
// total acumulado del disparo.
BOOST_AUTO_TEST_CASE(varios_perdigones_suman_lo_mismo_que_un_solo_impacto) {
    float dealt = 0.0f;
    int paid = 0;

    for (int i = 0; i < 5; ++i) {
        const float before = dealt;
        dealt += 7.0f;
        paid += CreditWallet::CreditsForDamage(dealt, 100.0f, 30)
              - CreditWallet::CreditsForDamage(before, 100.0f, 30);
    }

    BOOST_TEST(paid == CreditWallet::CreditsForDamage(35.0f, 100.0f, 30));
}

BOOST_AUTO_TEST_SUITE_END()
