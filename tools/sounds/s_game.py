"""Créditos, estructuras y turnos (assets/sounds/credits/, build/, game/)."""
from synth import (sound, noise, env_exp, lowpass, band, mix, at, modal, grains,
                   room_ir, space)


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
