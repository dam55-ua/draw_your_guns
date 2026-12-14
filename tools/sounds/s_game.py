"""Créditos, estructuras y turnos (assets/sounds/credits/, build/, game/)."""
import numpy as np

from synth import (sound, n, noise, env, env_exp, lowpass, band, mix, at, modal, grains,
                   room_ir, space)
from instruments import note, brass, timpani, war_snare, snare_roll, crash, bass_drum
from s_ui import click


def coin(rng, f0=2650, dur=0.35):
    """Moneda que tintinea: parciales inarmónicos de un disco metálico pequeño."""
    ratios = [1.0, 1.47, 2.09, 2.56, 3.39]
    freqs = [f0 * r * (1 + 0.004 * rng.standard_normal()) for r in ratios]
    tone = modal(freqs, [0.12, 0.08, 0.05, 0.04, 0.025], [1.0, 0.6, 0.45, 0.3, 0.2], dur)
    tick = band(noise(0.004, rng), lo=4000) * env_exp(0.004, 0.0006, attack=0.0001)
    return mix(0.5 * tick, tone / abs(tone).max())


@sound("credits/gain.wav", level=-20)
def gain(rng):
    # daño parcial: dos monedas que caen una sobre otra
    return mix(coin(rng, 2650), at(0.8 * coin(rng, 3180), 0.07))


@sound("credits/gain_big.wav", level=-19)
def gain_big(rng):
    # una vida entera: un puñado de monedas, cada vez más agudas
    out = [at((0.6 + 0.4 * rng.random()) * coin(rng, 2400 * 1.06 ** k), 0.055 * k)
           for k in range(7)]
    return mix(*out)


@sound("build/place.wav", level=-16)
def place(rng):
    # tablón que se asienta: golpe de madera (modos graves con caída corta),
    # un golpe sordo y algo de polvo/arenilla
    knock = modal([180, 410, 690, 1150], [0.05, 0.035, 0.02, 0.012],
                  [1.0, 0.7, 0.4, 0.25], 0.25)
    knock /= abs(knock).max()
    thud = lowpass(noise(0.15, rng), 250) * env_exp(0.15, 0.03, attack=0.001)
    thud /= abs(thud).max()
    dust = grains(rng, 0.4, 25, 0.02, 0.3, 0.015, 800, 6000, 0.004, curve=1.5)
    dry = mix(0.9 * knock, 0.8 * thud, 0.25 * dust)
    return space(dry, room_ir(rng, 0.3, 0.06, bright=5000, dark=800), wet=0.2)


@sound("game/turn_start.wav", level=-18)
def turn_start(rng):
    # campana de recepción de saloon: parciales de campana (hum, fundamental,
    # tercera menor, quinta, octava...) con caídas largas
    f = 1046.5  # Do6
    ratios = [0.5, 1.0, 1.2, 1.5, 2.0, 2.5, 3.0, 4.07]
    taus = [0.6, 0.45, 0.3, 0.25, 0.2, 0.12, 0.09, 0.06]
    amps = [0.3, 1.0, 0.5, 0.35, 0.45, 0.2, 0.15, 0.1]
    bell = modal([f * r for r in ratios], taus, amps, 1.2)
    strike = band(noise(0.005, rng), lo=3000) * env_exp(0.005, 0.0008, attack=0.0001)
    return mix(0.4 * strike, bell / abs(bell).max())


# --------------------------------------------------------------------------
# Estructuras (madera)
# --------------------------------------------------------------------------

def wood(rng, f0=420, ring=0.03, dur=0.15):
    """Golpe de madera: modos casi inarmónicos con caída corta y un chasquido."""
    knock = modal([f0, f0 * 2.31, f0 * 3.9, f0 * 6.4], [ring, ring * 0.6, ring * 0.35, ring * 0.2],
                  [1.0, 0.6, 0.35, 0.2], dur)
    tick = band(noise(0.006, rng), lo=2000) * env_exp(0.006, 0.0008, attack=0.0001)
    return mix(knock / abs(knock).max(), 0.4 * tick)


def creak(rng, dur, f0=160, f1=110):
    """Crujido de madera: pulsos de fricción irregulares filtrados (stick-slip)."""
    out = [np.zeros(n(dur))]
    pos = 0.0
    while pos < dur:
        f = f0 + (f1 - f0) * pos / dur
        out.append(at(wood(rng, rng.uniform(600, 900), 0.004, 0.02) * rng.uniform(0.3, 1.0), pos))
        pos += rng.uniform(0.7, 1.3) / f * 6
    return lowpass(mix(*out)[:n(dur)], 3000)  # exactamente dur segundos


@sound("build/menu_open.wav", level=-23)
def menu_open(rng):
    # caja de herramientas: cierre que salta, bisagra que cruje y herramientas
    # que traquetean
    latch = mix(click(rng, 1500), at(0.7 * click(rng, 1200), 0.03))
    hinge = creak(rng, 0.18) * env([(0, 0.4), (0.05, 1.0), (0.18, 0)])
    tools = grains(rng, 0.3, 8, 0.0, 0.2, 0.03, 1500, 7000, 0.008)
    return mix(0.6 * latch, at(0.5 * hinge, 0.05), at(0.25 * tools, 0.12))


@sound("build/select.wav", level=-25)
def select(rng):
    # elegir suelo, pared o escalera: golpecito de bloque de madera
    return wood(rng, 880, ring=0.025, dur=0.12)


@sound("build/flip.wav", level=-24)
def flip(rng):
    # girar la escalera: el tablón gira en el aire y apoya
    d = 0.12
    swish = band(noise(d, rng), lo=600, hi=4000) * env([(0, 0.2), (0.07, 1.0), (d, 0)])
    return mix(0.4 * swish, at(wood(rng, 520, 0.03, 0.15), 0.1))


@sound("build/invalid.wav", level=-23)
def invalid(rng):
    # no se puede colocar: dos golpes sordos de madera que bajan
    return mix(lowpass(wood(rng, 330, 0.03), 1500),
               at(lowpass(wood(rng, 250, 0.04, 0.2), 1200), 0.12))


@sound("build/damage.wav", level=-19)
def damage(rng):
    # la estructura recibe daño: golpe en la madera y crujido de fibras que ceden
    crack = grains(rng, 0.15, 15, 0.0, 0.08, 0.004, 2500, 10000, 0.001, curve=1.5)
    return mix(wood(rng, 380, 0.035, 0.2), 0.4 * crack, at(0.35 * creak(rng, 0.2, 200, 120), 0.04))


@sound("build/destroy.wav", level=-15)
def destroy(rng):
    # la estructura se rompe: chasquido fuerte, astillas, tablones que caen y polvo
    d = 1.2
    snap = band(noise(0.03, rng), lo=800) * env_exp(0.03, 0.004, attack=0.0003)
    splinters = grains(rng, d, 60, 0.0, 0.4, 0.006, 2500, 11000, 0.0015, curve=2.0)
    planks = mix(*[at(rng.uniform(0.3, 1.0) * wood(rng, rng.uniform(220, 520), 0.03, 0.2),
                      rng.uniform(0.15, 0.9) ** 1.3) for _ in range(9)])
    thud = lowpass(noise(0.3, rng), 250) * env_exp(0.3, 0.06, attack=0.002)
    dust = band(noise(d, rng), lo=500, hi=4000) * env_exp(d, 0.3, attack=0.05)
    dry = mix(snap / abs(snap).max(), 0.45 * splinters, 0.6 * planks / abs(planks).max(),
              0.8 * thud / abs(thud).max(), 0.15 * dust / abs(dust).max())
    return space(dry, room_ir(rng, 0.6, 0.12, bright=5000, dark=700), wet=0.2)


# --------------------------------------------------------------------------
# Rondas, turnos y fin de partida (a juego con la marcha de la música)
# --------------------------------------------------------------------------

def stinger(rng, dry, tail=1.6, tau=0.4, wet=0.35):
    return space(dry, room_ir(rng, tail, tau, bright=5000, dark=600), wet=wet)


@sound("game/round_start.wav", level=-16)
def round_start(rng):
    # empieza una ronda: toque de corneta (ta-ta-taaa) sobre un golpe de caja
    call = mix(brass(note("A4"), 0.13, rng), at(brass(note("A4"), 0.13, rng), 0.16),
               at(brass(note("D5"), 0.8, rng), 0.32))
    return stinger(rng, mix(0.5 * war_snare(rng), call, at(0.3 * war_snare(rng), 0.32)))


@sound("game/turn_timeout.wav", level=-19)
def turn_timeout(rng):
    # se acaba el turno: tres tics de reloj que se aceleran y un golpe de campana grave
    ticks = mix(click(rng, 2600, 0.03), at(click(rng, 2600, 0.03), 0.22),
                at(click(rng, 2600, 0.03), 0.38))
    bell = modal([note("D4") * r for r in [0.5, 1.0, 1.2, 1.5, 2.0, 2.5]],
                 [0.8, 0.6, 0.4, 0.3, 0.25, 0.15], [0.4, 1.0, 0.5, 0.35, 0.4, 0.2], 1.4)
    return mix(0.6 * ticks, at(bell / abs(bell).max(), 0.5))


@sound("game/victory_sting.wav", level=-14)
def victory_sting(rng):
    # gana un equipo: fanfarria en Re mayor (re-fa#-la-re) con timbales y platillo
    notes = [("D4", 0.0, 0.18), ("F#4", 0.18, 0.18), ("A4", 0.36, 0.18), ("D5", 0.54, 1.4)]
    fanfare = mix(*[at(brass(note(nm), d, rng), st) for nm, st, d in notes])
    chord = mix(*[at(0.5 * brass(note(nm), 1.4, rng), 0.54) for nm in ("D4", "F#4", "A4")])
    drums = mix(at(timpani(note("D3"), rng), 0.54), at(0.7 * timpani(note("A2"), rng), 0.0),
                at(0.5 * crash(rng, 2.0), 0.54), at(0.4 * snare_roll(rng, 0.5), 0.04))
    return stinger(rng, mix(fanfare, chord, 0.6 * drums))


@sound("game/draw_sting.wav", level=-16)
def draw_sting(rng):
    # empate: dos acordes de metales que se quedan en suspenso (no resuelven)
    # sobre un redoble suave de timbal
    first = mix(*[brass(note(nm), 0.7, rng) for nm in ("D4", "A4", "D5")])
    second = mix(*[brass(note(nm), 1.3, rng) for nm in ("C4", "G4", "Bb4")])
    roll = mix(*[at(timpani(note("D3"), rng, 0.4) * (0.3 + 0.4 * k / 14), 0.07 * k)
                 for k in range(15)])
    return stinger(rng, mix(0.8 * first, at(0.8 * second, 0.75), 0.25 * roll))


@sound("game/team_eliminated.wav", level=-15)
def team_eliminated(rng):
    # cae el último jugador de un equipo: golpe de orquesta en Re menor
    # (metales graves, bombo, timbal y platillo) que se apaga
    chord = mix(*[brass(note(nm), 0.9, rng) for nm in ("D3", "A3", "D4", "F4")])
    hit = mix(bass_drum(rng, 0.8), 0.8 * timpani(note("D2") * 2, rng), 0.4 * crash(rng, 1.8))
    return stinger(rng, mix(chord, hit), tail=2.0, tau=0.5, wet=0.4)
