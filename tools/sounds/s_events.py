"""Eventos del mapa (assets/sounds/events/): UFO Loco, subida del mar y ataque aéreo."""
import math

import numpy as np

from synth import (sound, SR, n, t, osc, noise, env, env_exp, ramp, band, lowpass, highpass,
                   mix, at, grains, loop_crossfade, room_ir, space)
from instruments import note, brass, timpani


# --------------------------------------------------------------------------
# UFO Loco: ciencia ficción de serie B (zumbidos que baten, vibrato, theremin)
# --------------------------------------------------------------------------

def warble(f, dur, vib_rate, vib_depth):
    """Seno con vibrato (FM) calculado con la fase exacta, para que si f y
    vib_rate dan un número entero de ciclos en dur el resultado sea un bucle."""
    x = t(dur)
    if np.ndim(f):
        ph = 2 * math.pi * np.cumsum(f) / SR
    else:
        ph = 2 * math.pi * f * x
    return np.sin(ph + vib_depth * np.sin(2 * math.pi * vib_rate * x))


@sound("events/ufo_hover_loop.wav", level=-24, loop=True)
def ufo_hover_loop(rng):
    # zumbido del platillo flotando (bucle exacto de 2 s): dos graves que baten
    # (110 y 112 Hz), un tono con vibrato lento y un soplo suave. Todas las
    # frecuencias dan ciclos enteros en 2 s, así que cierra sin corte.
    d = 2.0
    hum = osc(110, d, "tri") + osc(112, d, "tri") + 0.4 * osc(220, d)
    whine = warble(660, d, 2.5, 6.0)
    x = mix(0.6 * hum, 0.25 * whine)
    air = band(noise(d + 0.3, rng), lo=300, hi=2500)
    air = loop_crossfade(air, d, 0.2)
    return mix(x, 0.08 * air / abs(air).max())


@sound("events/ufo_arrive.wav", level=-19)
def ufo_arrive(rng):
    # llega el platillo: silbido de theremin que baja de tono mientras se
    # acerca, soplo que crece y entra el zumbido grave
    d = 1.6
    f = ramp(1400, 440, d)
    whine = warble(f, d, 6.0, 3.0) * env([(0, 0), (0.2, 0.8), (1.2, 1.0), (d, 0.4)])
    whoosh = lowpass(highpass(noise(d, rng), 300), ramp(800, 4000, d)) * env(
        [(0, 0.1), (1.3, 1.0), (d, 0.2)])
    hum = (osc(110, d, "tri") + osc(112, d, "tri")) * env([(0, 0), (0.8, 0.2), (d, 1.0)])
    return mix(0.5 * whine, 0.3 * whoosh / abs(whoosh).max(), 0.4 * hum)


@sound("events/ufo_leave.wav", level=-20)
def ufo_leave(rng):
    # se va: el silbido sube rápido y se aleja
    d = 1.2
    whine = warble(ramp(440, 1800, d), d, 7.0, 2.0) * env([(0, 1.0), (0.6, 0.8), (d, 0)])
    whoosh = lowpass(highpass(noise(d, rng), 300), ramp(4000, 800, d)) * env(
        [(0, 1.0), (0.3, 0.8), (d, 0)])
    return mix(0.5 * whine, 0.3 * whoosh / abs(whoosh).max())


@sound("events/ufo_charge.wav", level=-20)
def ufo_charge(rng):
    # carga el rayo: tono que sube con un trémolo cada vez más rápido y chispas
    d = 1.5
    x = t(d)
    tone = warble(ramp(180, 1100, d), d, 0.0, 0.0) + 0.5 * warble(ramp(360, 2200, d), d, 0.0, 0.0)
    trem_rate = 6 + 30 * (x / d) ** 2
    trem = 0.6 + 0.4 * np.sin(2 * math.pi * np.cumsum(trem_rate) / SR)
    sparks = grains(rng, d, 40, 0.3, d, 0.005, 3000, 12000, 0.0012, curve=0.6)
    return mix(tone * trem * env([(0, 0.2), (d * 0.9, 1.0), (d, 0.6)], d), 0.3 * sparks)


@sound("events/ufo_beam.wav", level=-16)
def ufo_beam(rng):
    # dispara el rayo: 'piuuu' que baja y un zumbido eléctrico que dura
    d = 0.9
    zap = osc(ramp(2400, 300, 0.25), 0.25, "saw") * env_exp(0.25, 0.08, attack=0.001)
    buzz_f = 150 * (1 + 0.02 * np.sin(2 * math.pi * 31 * t(d)))
    buzz = lowpass(osc(buzz_f, d, "saw") + 0.5 * osc(buzz_f * 1.5, d, "square"), 2500)
    crackle = grains(rng, d, 50, 0.0, d, 0.004, 2500, 10000, 0.001, curve=1.0)
    buzz = mix(buzz, 0.4 * crackle) * env([(0, 0), (0.05, 1.0), (0.6, 0.8), (d, 0)])
    return mix(0.8 * lowpass(zap, 6000), 0.6 * buzz)


# --------------------------------------------------------------------------
# Subida del mar
# --------------------------------------------------------------------------

@sound("events/water_alarm.wav", level=-18)
def water_alarm(rng):
    # alarma de inundación: sirena de dos tonos (alto-bajo) tres veces
    def tone(f, dur):
        x = lowpass(osc(f, dur, "square") + 0.6 * osc(f * 1.5, dur, "saw"), 2500)
        return x * env([(0, 0), (0.01, 1.0), (dur - 0.02, 1.0), (dur, 0)], dur)
    out = [at(tone(880 if k % 2 == 0 else 660, 0.22), 0.24 * k) for k in range(6)]
    return space(mix(*out), room_ir(rng, 0.8, 0.2, bright=4000, dark=800), wet=0.25)


@sound("events/water_rise_loop.wav", level=-26, loop=True)
def water_rise_loop(rng):
    # el agua sube (bucle de 3 s): oleaje grave que va y viene y burbujeo suave
    d = 3.0
    total = d + 0.4
    swell = 0.6 + 0.4 * np.sin(2 * math.pi * t(total) / 1.5)  # olas cada 1,5 s
    rush = lowpass(noise(total, rng), 900) * swell
    lap = band(noise(total, rng), lo=600, hi=4000) * (0.3 + 0.7 * np.clip(swell - 0.6, 0, 1) / 0.4)
    bubbles = []
    for _ in range(25):
        bd = 0.04
        f = rng.uniform(400, 1000)
        b = osc(ramp(f, f * 1.8, bd), bd) * env_exp(bd, 0.012, attack=0.002)
        bubbles.append(at(rng.uniform(0.2, 0.6) * b, rng.uniform(0, total - bd)))
    x = mix(rush / abs(rush).max(), 0.3 * lap / abs(lap).max(), 0.3 * mix(*bubbles))[:n(total)]
    return loop_crossfade(x, d, 0.3)


@sound("events/splash.wav", level=-18)
def splash(rng):
    # algo cae al agua: chapuzón, gotas que caen y un 'glup'
    d = 0.45
    body = band(noise(d, rng), lo=250, hi=7000) * env_exp(d, 0.09, attack=0.002)
    drops = grains(rng, 0.7, 35, 0.04, 0.6, 0.015, 2000, 9000, 0.004, curve=1.4)
    glup = osc(ramp(300, 700, 0.06), 0.06) * env_exp(0.06, 0.02, attack=0.002)
    return mix(body / abs(body).max(), 0.35 * drops, at(0.4 * glup, 0.12))


# --------------------------------------------------------------------------
# Ataque aéreo
# --------------------------------------------------------------------------

@sound("events/airstrike_siren.wav", level=-18)
def airstrike_siren(rng):
    # sirena antiaérea: sube despacio, se mantiene y baja (sirena mecánica)
    d = 3.2
    f = env([(0, 180), (1.0, 620), (2.2, 640), (d, 250)], d)
    x = lowpass(osc(f, d, "saw") + 0.5 * osc(f * 2, d, "tri"), 2200)
    x *= 1 + 0.08 * np.sin(2 * math.pi * 7 * t(d))
    x *= env([(0, 0), (0.6, 1.0), (2.6, 1.0), (d, 0)], d)
    return space(x, room_ir(rng, 1.5, 0.45, bright=3000, dark=500), wet=0.45,
                 reflections=[(0.35, 0.25, 1500)])


@sound("events/plane_flyby.wav", level=-19)
def plane_flyby(rng):
    # avión que pasa: motor de hélice (zumbido con pulsos) que se acerca y se
    # aleja con efecto Doppler (el tono baja al pasar)
    d = 3.5
    x = t(d)
    doppler = 1.12 - 0.24 / (1 + np.exp(-(x - 1.75) * 4))
    f = 95 * doppler
    engine = osc(f, d, "saw") + 0.6 * osc(f * 2, d, "saw") + 0.3 * osc(f * 3, d, "square")
    prop = 0.7 + 0.3 * np.sin(2 * math.pi * np.cumsum(28 * doppler) / SR)
    near = np.exp(-((x - 1.75) / 0.9) ** 2)
    engine = lowpass(engine * prop, 600 + 2500 * near)
    wind = band(noise(d, rng), lo=400, hi=4000) * near
    return mix(engine * (0.15 + 0.85 * near), 0.25 * wind / abs(wind).max())


@sound("events/missile_whistle.wav", level=-18)
def missile_whistle(rng):
    # bomba que cae: silbido que baja de tono y crece al acercarse
    d = 1.6
    tone = warble(ramp(2100, 650, d), d, 9.0, 1.5)
    air = band(noise(d, rng), lo=1000, hi=6000)
    x = mix(tone, 0.25 * air / abs(air).max())
    return x * env([(0, 0.1), (1.2, 0.7), (1.55, 1.0), (d, 0)], d)


@sound("events/event_announce.wav", level=-16)
def event_announce(rng):
    # empieza un evento: redoble de timbal que crece y un acorde de metales
    # inesperado (Sib mayor, fuera del Re menor de la música): '¡atención!'
    roll = mix(*[at(timpani(note("D3"), rng, 0.4) * (0.2 + 0.8 * k / 11), 0.055 * k)
                 for k in range(12)])
    stab = mix(*[brass(note(nm), 0.9, rng) for nm in ("Bb3", "F4", "Bb4", "D5")])
    dry = mix(0.4 * roll, at(stab, 0.66), at(0.6 * timpani(note("Bb2"), rng), 0.66))
    return space(dry, room_ir(rng, 1.5, 0.4, bright=5000, dark=600), wet=0.35)
