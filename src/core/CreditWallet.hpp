#pragma once
#include <cmath>

// Créditos de cada equipo (issue #94). Índice 0 = equipo izquierdo,
// 1 = equipo derecho, igual que el inventario compartido.
// Solo cabecera y sin raylib (como RoundTracker) para poder probarla con CTest.
class CreditWallet {
    int credits[2] = { 0, 0 };

    static bool IsValidTeam(int team) { return team == 0 || team == 1; }

public:
    void Reset(int initial) {
        const int start = initial > 0 ? initial : 0;
        credits[0] = start;
        credits[1] = start;
    }

    int Get(int team) const { return IsValidTeam(team) ? credits[team] : 0; }

    bool CanAfford(int team, int cost) const {
        return IsValidTeam(team) && cost >= 0 && credits[team] >= cost;
    }

    void Earn(int team, int amount) {
        if (IsValidTeam(team) && amount > 0) credits[team] += amount;
    }

    // Descuenta el coste solo si hay saldo; si no, no toca nada y devuelve false.
    bool TrySpend(int team, int cost) {
        if (!CanAfford(team, cost)) return false;
        credits[team] -= cost;
        return true;
    }

    // Créditos por haber quitado hpLost de vida a un enemigo con maxHp de vida
    // máxima: una vida completa paga creditsPerHit y un impacto parcial paga
    // en proporción (redondeado).
    static int CreditsForDamage(float hpLost, float maxHp, int creditsPerHit) {
        if (hpLost <= 0.0f || maxHp <= 0.0f || creditsPerHit <= 0) return 0;
        const float fraction = hpLost < maxHp ? hpLost / maxHp : 1.0f;
        return static_cast<int>(std::lround(fraction * static_cast<float>(creditsPerHit)));
    }

    // Coste de un nivel de potencia: el nivel 1 es gratis y el resto cuesta
    // nivel × coste base.
    static int PowerLevelCost(int level, int baseCost) {
        return level <= 1 ? 0 : level * baseCost;
    }
};
