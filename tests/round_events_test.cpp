#define BOOST_TEST_MODULE RoundEvents
#include <boost/test/unit_test.hpp>

#include <MapEvent.hpp>
#include <RoundTracker.hpp>

#include <memory>
#include <vector>

// Sustituto mínimo: MapEventManager no necesita una partida gráfica.
class MainGameState {};

// Evento falso que empieza en la ronda 6 y cuenta cuántas veces arranca.
struct FakeEvent : MapEvent {
    MapEventType type;
    int& starts;
    bool active = false;

    FakeEvent(MapEventType t, int& s) : type(t), starts(s) {}
    MapEventType Type() const override { return type; }
    bool ShouldStart(int round) const override { return round == 6; }
    void Start(MainGameState&, int) override { ++starts; active = true; }
    void Update(MainGameState&, float) override { active = false; }
    void Render() const override {}
    bool IsActive() const override { return active; }
};

// Partida de cuatro jugadores, todos vivos, en la ronda 1.
struct RoundFixture {
    RoundTracker rounds;
    std::vector<bool> alive = std::vector<bool>(4, true);

    RoundFixture() { rounds.Reset(4); }
};

BOOST_FIXTURE_TEST_SUITE(Rondas, RoundFixture)

BOOST_AUTO_TEST_CASE(los_turnos_avanzan_en_orden_dentro_de_la_ronda) {
    BOOST_TEST(rounds.Advance(0, alive) == 1);
    BOOST_TEST(rounds.Advance(1, alive) == 2);
    BOOST_TEST(rounds.Advance(2, alive) == 3);
    BOOST_TEST(rounds.GetRound() == 1);
}

BOOST_AUTO_TEST_CASE(la_ronda_sube_cuando_han_jugado_todos) {
    for (int player = 0; player < 3; ++player) rounds.Advance(player, alive);

    const int next = rounds.Advance(3, alive);

    BOOST_TEST(next == 0);
    BOOST_TEST(rounds.GetRound() == 2);
}

BOOST_AUTO_TEST_CASE(los_jugadores_muertos_se_saltan) {
    alive[1] = false;

    const int next = rounds.Advance(0, alive);

    BOOST_TEST(next == 2);
    BOOST_TEST(rounds.GetRound() == 1);
}

BOOST_AUTO_TEST_CASE(la_ronda_sube_cuando_han_jugado_todos_los_vivos) {
    alive[1] = false;
    alive[3] = false;
    rounds.Advance(0, alive);

    const int next = rounds.Advance(2, alive);

    BOOST_TEST(next == 0);
    BOOST_TEST(rounds.GetRound() == 2);
}

BOOST_AUTO_TEST_CASE(sin_jugadores_vivos_no_hay_siguiente_turno) {
    const std::vector<bool> nobody(4, false);

    BOOST_TEST(rounds.Advance(0, nobody) == -1);
}

BOOST_AUTO_TEST_CASE(reset_vuelve_a_la_ronda_1) {
    for (int player = 0; player < 4; ++player) rounds.Advance(player, alive);
    BOOST_REQUIRE(rounds.GetRound() == 2);

    rounds.Reset(4);

    BOOST_TEST(rounds.GetRound() == 1);
}

BOOST_AUTO_TEST_CASE(la_cuenta_se_mantiene_tras_un_millon_de_turnos) {
    rounds.Reset(8);
    alive.assign(8, true);
    int current = 0;

    for (int i = 0; i < 1000000; ++i) current = rounds.Advance(current, alive);

    BOOST_TEST(current == 0);
    BOOST_TEST(rounds.GetRound() == 125001);   // 1 + 1000000 / 8
}

BOOST_AUTO_TEST_SUITE_END()

// Solo el ovni está activado en la partida; el agua, no.
struct EventFixture {
    MainGameState game;
    int ufoStarts = 0;
    int waterStarts = 0;
    MapEventManager manager{{true, false, false}};

    EventFixture() {
        manager.Add(std::make_unique<FakeEvent>(MapEventType::Ufo, ufoStarts));
        manager.Add(std::make_unique<FakeEvent>(MapEventType::Water, waterStarts));
    }
};

BOOST_FIXTURE_TEST_SUITE(Eventos, EventFixture)

BOOST_AUTO_TEST_CASE(no_empieza_nada_antes_de_su_ronda) {
    manager.BeginRound(game, 5);

    BOOST_TEST(ufoStarts == 0);
    BOOST_TEST(!manager.IsActive());
}

BOOST_AUTO_TEST_CASE(solo_empiezan_los_eventos_activados) {
    manager.BeginRound(game, 6);

    BOOST_TEST(ufoStarts == 1);
    BOOST_TEST(waterStarts == 0);
    BOOST_TEST(manager.IsActive());
}

BOOST_AUTO_TEST_CASE(un_evento_no_empieza_dos_veces_en_la_misma_ronda) {
    manager.BeginRound(game, 6);
    manager.BeginRound(game, 6);

    BOOST_TEST(ufoStarts == 1);
}

BOOST_AUTO_TEST_CASE(el_gestor_queda_inactivo_cuando_termina_el_evento) {
    manager.BeginRound(game, 6);
    BOOST_REQUIRE(manager.IsActive());

    manager.Update(game, 0.1f);

    BOOST_TEST(!manager.IsActive());
}

BOOST_AUTO_TEST_SUITE_END()
