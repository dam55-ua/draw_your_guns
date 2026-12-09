#include <CreditWallet.hpp>
#include <cassert>
#include <iostream>

int main() {
    CreditWallet wallet;

    // Reset deja a los dos equipos con el saldo inicial.
    wallet.Reset(30);
    assert(wallet.Get(0) == 30 && wallet.Get(1) == 30);

    // Ganar créditos solo afecta al equipo indicado.
    wallet.Earn(0, 15);
    assert(wallet.Get(0) == 45 && wallet.Get(1) == 30);

    // Cantidades no positivas no cambian nada.
    wallet.Earn(1, 0);
    wallet.Earn(1, -10);
    assert(wallet.Get(1) == 30);

    // Gastar con saldo descuenta solo al equipo indicado.
    assert(wallet.TrySpend(0, 20));
    assert(wallet.Get(0) == 25 && wallet.Get(1) == 30);

    // Sin saldo suficiente no se descuenta nada y el saldo nunca es negativo.
    assert(!wallet.TrySpend(0, 26));
    assert(wallet.Get(0) == 25);

    // Se puede gastar justo todo el saldo.
    assert(wallet.TrySpend(0, 25));
    assert(wallet.Get(0) == 0);
    assert(!wallet.TrySpend(0, 1));

    // Un coste negativo no sirve para ganar créditos.
    assert(!wallet.TrySpend(1, -5));
    assert(wallet.Get(1) == 30);

    // CanAfford no modifica el saldo.
    assert(wallet.CanAfford(1, 30) && !wallet.CanAfford(1, 31));
    assert(wallet.Get(1) == 30);

    // Equipos fuera de rango se ignoran.
    wallet.Earn(2, 100);
    wallet.Earn(-1, 100);
    assert(wallet.Get(2) == 0 && wallet.Get(-1) == 0);
    assert(!wallet.TrySpend(2, 0));
    assert(wallet.Get(0) == 0 && wallet.Get(1) == 30);

    // Un saldo inicial negativo se queda en 0.
    wallet.Reset(-5);
    assert(wallet.Get(0) == 0 && wallet.Get(1) == 0);

    // Coste de los niveles de potencia: el nivel 1 es gratis.
    assert(CreditWallet::PowerLevelCost(1, 5) == 0);
    assert(CreditWallet::PowerLevelCost(2, 5) == 10);
    assert(CreditWallet::PowerLevelCost(3, 5) == 15);

    std::cout << "OK\n";
}
