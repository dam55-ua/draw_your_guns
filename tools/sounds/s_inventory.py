"""Rueda de inventario, tienda y potencia (assets/sounds/inventory/, credits/)."""
import numpy as np

from synth import (sound, osc, noise, env, env_exp, ramp, band, lowpass, highpass, mix,
                   at, modal)
from s_ui import UI, chime, click
from s_weapons import metal_hit
from s_game import coin

INV = UI + 2  # algo más presente que el menú: pasa durante la partida


def ratchet(rng, dur, first_gap, last_gap, freq=1800):
    """Trinquete: clics cuyo intervalo pasa de first_gap a last_gap (acelera o frena)."""
    out = np.zeros(int(dur * 44100) + 2000)
    pos = 0.0
    while pos < dur:
        c = click(rng, freq * (1 + 0.03 * rng.standard_normal()), 0.02)
        i = int(pos * 44100)
        out[i:i + len(c)] += c * (0.6 + 0.4 * rng.random())
        g = first_gap + (last_gap - first_gap) * pos / dur
        pos += g
    return out


@sound("inventory/wheel_open.wav", level=INV)
def wheel_open(rng):
    # la rueda gira y se abre: trinquete que acelera y un soplo que sube
    d = 0.22
    whoosh = highpass(lowpass(noise(d, rng), ramp(600, 5000, d)), 300)
    whoosh *= env([(0, 0.3), (0.15, 1.0), (d, 0)])
    return mix(0.7 * ratchet(rng, 0.18, 0.045, 0.018), 0.35 * whoosh,
               at(0.5 * chime(1568, 0.2, 0.05, bright=0.2), 0.17))


@sound("inventory/wheel_close.wav", level=INV - 1)
def wheel_close(rng):
    # al revés: soplo que baja, trinquete que frena y un golpe suave al cerrar
    d = 0.2
    whoosh = highpass(lowpass(noise(d, rng), ramp(5000, 600, d)), 300)
    whoosh *= env([(0, 0.6), (0.05, 1.0), (d, 0)])
    thunk = lowpass(noise(0.06, rng), 600) * env_exp(0.06, 0.012)
    return mix(0.35 * whoosh, 0.7 * ratchet(rng, 0.16, 0.018, 0.045),
               at(0.8 * thunk / abs(thunk).max(), 0.17))


@sound("inventory/wheel_hover.wav", level=INV - 6)
def wheel_hover(rng):
    # muesca de la rueda: más grave y de madera que el hover de los menús
    return mix(click(rng, 1150, 0.03),
               0.5 * modal([620, 1710], [0.012, 0.005], [1.0, 0.4], 0.04))


@sound("inventory/equip.wav", level=-18)
def equip(rng):
    # sacar el arma de la funda: roce de cuero y el arma que encaja en la mano
    d = 0.14
    rustle = band(noise(d, rng), lo=900, hi=5000)
    flutter = np.abs(lowpass(noise(d, rng), 90))
    rustle *= flutter / flutter.max() * env([(0, 0.4), (0.05, 1.0), (d, 0)])
    return mix(0.4 * rustle, at(metal_hit(rng, 1300, ring=0.03, dur=0.2), 0.11),
               at(0.4 * metal_hit(rng, 2100, ring=0.02, dur=0.15), 0.125))


@sound("inventory/buy.wav", level=-19)
def buy(rng):
    # caja registradora: palanca que baja, cajón que se abre y la campanilla,
    # con unas monedas
    lever = mix(click(rng, 900, 0.04), at(0.7 * click(rng, 700, 0.04), 0.03))
    drawer = lowpass(noise(0.12, rng), 1500) * env([(0, 0), (0.02, 1.0), (0.12, 0)])
    bell = modal([2093, 2093 * 2.76, 2093 * 5.4], [0.25, 0.12, 0.05], [1.0, 0.4, 0.2], 0.7)
    return mix(0.6 * lever, at(0.3 * drawer, 0.05), at(0.8 * bell, 0.09),
               at(0.35 * coin(rng, 2900), 0.2), at(0.3 * coin(rng, 3300), 0.26))


@sound("inventory/denied.wav", level=UI)
def denied(rng):
    # 'no': dos zumbidos graves cortos que bajan
    def buzz(freq, dur):
        tone = lowpass(osc(freq, dur, "square") + 0.5 * osc(freq * 1.01, dur, "saw"), 1800)
        return tone * env([(0, 0), (0.005, 1.0), (dur - 0.02, 0.8), (dur, 0)], dur)
    return mix(buzz(196, 0.09), at(buzz(147, 0.14), 0.11))


@sound("inventory/replenish.wav", level=-20)
def replenish(rng):
    # caja de munición: cartuchos que tintinean al caer y tres notas que suben
    rattle = mix(*[at((0.3 + 0.7 * rng.random()) * metal_hit(rng, rng.uniform(2200, 3400),
                                                               ring=0.015, dur=0.08),
                      rng.uniform(0.0, 0.18)) for _ in range(9)])
    notes = mix(chime(1046.5, 0.18, 0.06), at(chime(1318.5, 0.18, 0.06), 0.08),
                at(chime(1568.0, 0.3, 0.1), 0.16))
    return mix(0.5 * rattle / abs(rattle).max(), at(0.8 * notes, 0.12))


def sweep(rng, f0, f1, dur):
    """Barrido de 'carga' con trémolo rápido y algo de brillo."""
    x = osc(ramp(f0, f1, dur), dur, "tri") + 0.4 * osc(ramp(2 * f0, 2 * f1, dur), dur)
    trem = 1 + 0.35 * osc(28, dur)
    return x * trem * env([(0, 0), (0.01, 1.0), (dur * 0.7, 0.8), (dur, 0)], dur)


@sound("credits/power_up.wav", level=UI)
def power_up(rng):
    # sube un nivel de potencia. En el juego, subir el tono en cada nivel con
    # SetSoundPitch (p. ej. 1.0, 1.12, 1.26) en vez de tener un fichero por nivel.
    return mix(sweep(rng, 440, 880, 0.2), at(0.4 * chime(1760, 0.15, 0.04), 0.17))


@sound("credits/power_down.wav", level=UI - 1)
def power_down(rng):
    # baja un nivel: el mismo barrido hacia abajo, más apagado
    return lowpass(sweep(rng, 880, 440, 0.2), 3000)
