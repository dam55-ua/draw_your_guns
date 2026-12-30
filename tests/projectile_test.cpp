#define BOOST_TEST_MODULE Projectile
#include <boost/test/unit_test.hpp>

#include <Projectile.hpp>

// Tolerancias para comparar float: absoluta para el 0 y en % para el resto.
constexpr float NEAR_ZERO = 0.001f;
constexpr float TOLERANCE_PERCENT = 0.1f;

// Superficie horizontal: su normal apunta hacia arriba.
constexpr Vector2 FLOOR_NORMAL = { 0.0f, -1.0f };

// Proyectil con mecha de 3 s y un disparo desde (10, 20). Con esta velocidad y
// gravedad, a los 0,5 s está en (13, 24) con velocidad (6, 8).
struct ProjectileFixture {
    Projectile projectile;
    ShotData shot;

    ProjectileFixture() {
        projectile.Configure(nullptr, 2.0f, 8.0f, 0.0f, 3.0f);
        shot.origin = { 10.0f, 20.0f };
        shot.velocity = { 6.0f, 4.0f };
        shot.gravity = 8.0f;
        shot.power = 1.0f;
    }

    // Choca contra el suelo con rebote y fricción de 0,5: la velocidad pasa a
    // (3, -2). Si es menor que stopSpeed, el proyectil se queda parado.
    void LaunchAndBounce(float stopSpeed) {
        projectile.Launch(shot);
        projectile.Update(0.5f);
        projectile.Bounce({ 13.0f, 24.0f }, FLOOR_NORMAL, 0.5f, 0.5f, stopSpeed);
    }
};

BOOST_FIXTURE_TEST_SUITE(Lanzamiento, ProjectileFixture)

BOOST_AUTO_TEST_CASE(esta_inactivo_hasta_que_se_lanza) {
    BOOST_TEST(!projectile.IsActive());
}

BOOST_AUTO_TEST_CASE(al_lanzarlo_queda_activo_y_con_mecha) {
    projectile.Launch(shot);

    BOOST_TEST(projectile.IsActive());
    BOOST_TEST(projectile.HasFuse());
}

BOOST_AUTO_TEST_CASE(avanza_segun_su_velocidad_y_la_gravedad) {
    projectile.Launch(shot);

    projectile.Update(0.5f);

    BOOST_CHECK_CLOSE(projectile.GetPreviousPosition().x, 10.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetPreviousPosition().y, 20.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetPosition().x, 13.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetPosition().y, 24.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetVelocity().y, 8.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetTraveledDistance(), 5.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(desactivado_no_avanza_ni_gasta_mecha) {
    projectile.Launch(shot);
    projectile.Update(0.5f);

    projectile.Deactivate();
    projectile.Update(1.0f);

    BOOST_TEST(!projectile.IsActive());
    BOOST_CHECK_CLOSE(projectile.GetPosition().x, 13.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetFuseTimer(), 0.5f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_CASE(relanzarlo_reinicia_su_estado) {
    LaunchAndBounce(100.0f);
    BOOST_REQUIRE(projectile.IsResting());
    projectile.Deactivate();

    projectile.Launch(shot);

    BOOST_TEST(projectile.IsActive());
    BOOST_TEST(!projectile.IsResting());
    BOOST_CHECK_SMALL(projectile.GetTraveledDistance(), NEAR_ZERO);
    BOOST_CHECK_SMALL(projectile.GetFuseTimer(), NEAR_ZERO);
}

// Al pararse pierde la gravedad: el siguiente lanzamiento debe recuperarla.
BOOST_AUTO_TEST_CASE(relanzarlo_tras_pararse_recupera_la_gravedad) {
    LaunchAndBounce(100.0f);
    BOOST_REQUIRE(projectile.IsResting());

    projectile.Launch(shot);
    projectile.Update(0.5f);

    BOOST_CHECK_CLOSE(projectile.GetPosition().y, 24.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_FIXTURE_TEST_SUITE(Rebote, ProjectileFixture)

// El impacto invierte la componente normal y la fricción reduce ambas.
BOOST_AUTO_TEST_CASE(el_rebote_invierte_y_frena_la_velocidad) {
    LaunchAndBounce(1.0f);

    BOOST_CHECK_CLOSE(projectile.GetVelocity().x, 3.0f, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetVelocity().y, -2.0f, TOLERANCE_PERCENT);
    BOOST_TEST(!projectile.IsResting());
}

BOOST_AUTO_TEST_CASE(si_va_muy_lento_se_para_pero_sigue_activo) {
    LaunchAndBounce(4.0f);   // tras el rebote va a unos 3,6

    BOOST_TEST(projectile.IsResting());
    BOOST_TEST(projectile.IsActive());
}

BOOST_AUTO_TEST_CASE(parado_no_se_mueve_pero_la_mecha_sigue) {
    LaunchAndBounce(4.0f);
    BOOST_REQUIRE(projectile.IsResting());
    const Vector2 stopped = projectile.GetPosition();

    projectile.Update(0.5f);

    BOOST_CHECK_CLOSE(projectile.GetPosition().x, stopped.x, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetPosition().y, stopped.y, TOLERANCE_PERCENT);
    BOOST_CHECK_CLOSE(projectile.GetFuseTimer(), 1.0f, TOLERANCE_PERCENT);
}

BOOST_AUTO_TEST_SUITE_END()
