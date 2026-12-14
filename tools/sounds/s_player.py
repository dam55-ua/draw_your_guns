"""Sonidos del jugador (assets/sounds/player/).

Las voces son sintéticas: un diente de sierra (las cuerdas vocales) filtrado por
los formantes de una vocal (synth.voice). Se mantienen cortas y algo
caricaturescas, a juego con el estilo cartoon de los sprites.
"""
import numpy as np

from synth import (sound, n, osc, noise, env, env_exp, ramp, band, lowpass, highpass, mix,
                   at, clip, t, voice, grains, friedlander, loop_crossfade)
from s_ui import click


def body_hit(rng, dur=0.12, cut=350, tau=0.025):
    """Golpe sordo en el cuerpo: ruido grave con caída rápida (sin tono)."""
    hit = lowpass(noise(dur, rng), cut) * env_exp(dur, tau, attack=0.001)
    return hit / abs(hit).max()


@sound("player/hurt.wav", level=-16)
def hurt(rng):
    # golpe en el cuerpo + quejido corto '¡uh!' que cae de tono
    d = 0.22
    grunt = voice(ramp(260, 170, d), d, "u", rng, breath=0.25, rough=0.5)
    grunt *= env([(0, 0), (0.015, 1.0), (0.08, 0.8), (d, 0)])
    grunt /= abs(grunt).max()
    return clip(mix(0.8 * body_hit(rng), at(0.9 * grunt, 0.01)), 1.5)


@sound("player/death.wav", level=-15)
def death(rng):
    # Estertor: no es un golpe sino la vida que se va. Empieza con un quejido
    # de dolor que sube un poco y luego cae despacio de tono mientras pierde
    # fuerza; la voz se vuelve aire (cada vez más soplo) y se 'rompe' en pulsos
    # graves irregulares (voz de ultratumba / vocal fry) antes de apagarse en un
    # último suspiro. Después, el cuerpo cae.
    d = 0.62
    x = t(d)
    pitch = env([(0, 250), (0.07, 285), (0.2, 210), (0.42, 120), (d, 80)], d)
    pitch *= 1 + 0.03 * np.sin(2 * np.pi * 7 * x)  # temblor
    xf = np.clip(x / d, 0.0, 1.0)  # 0 -> 1 a lo largo del sonido
    voiced = (voice(pitch, d, "a", rng, breath=0.3, rough=0.6) * (1 - xf)
              + voice(pitch, d, "o", rng, breath=0.3, rough=0.6) * xf)
    airy = voice(pitch, d, "o", rng, breath=4.0)
    voiced /= abs(voiced).max()
    airy /= abs(airy).max()
    air = np.clip((x - 0.15) / (d - 0.15), 0.0, 1.0)  # cada vez más soplo
    moan = voiced * (1 - 0.8 * air) + 0.6 * airy * air
    # pulsos graves irregulares al final (la voz se quiebra)
    fry_rate = 32 + 10 * np.cumsum(rng.standard_normal(len(x))) / np.sqrt(len(x))
    pulses = np.clip(np.sin(2 * np.pi * np.cumsum(fry_rate) / 44100) * 3 - 1.5, 0, 1)
    fry = np.clip((x - 0.3) / 0.15, 0.0, 1.0)
    moan *= 1 - fry * (1 - pulses) * 0.85
    moan *= env([(0, 0), (0.005, 0.8), (0.08, 1.0), (0.3, 0.6), (d, 0)])
    moan /= abs(moan).max()
    fall = mix(body_hit(rng, 0.18, 200, 0.04),
               0.25 * grains(rng, 0.25, 10, 0.0, 0.18, 0.02, 300, 3000, 0.005))
    return mix(clip(moan, 1.3), at(0.55 * fall, d - 0.04))


# --------------------------------------------------------------------------
# Movimiento
# --------------------------------------------------------------------------

def footstep(rng, weight=1.0):
    """Bota sobre tierra: golpe sordo del tacón y crujido de arena."""
    thud = lowpass(noise(0.08, rng), 280 * weight) * env_exp(0.08, 0.012, attack=0.001)
    crunch = grains(rng, 0.08, 9, 0.0, 0.05, 0.012, 900, 6000, 0.003, curve=1.5)
    return mix(thud / abs(thud).max(), 0.45 * crunch / max(abs(crunch).max(), 1e-9))


for _k, _w in enumerate([1.0, 0.85, 1.15], start=1):
    # tres variantes para alternar y que andar no suene a metrónomo
    sound(f"player/step_{_k}.wav", level=-27)(lambda rng, w=_w: footstep(rng, w))


@sound("player/jump.wav", level=-22)
def jump(rng):
    # impulso: el pie arrastra la tierra y un 'hup' corto de esfuerzo
    d = 0.09
    scuff = band(noise(d, rng), lo=500, hi=5000) * env([(0, 1.0), (d, 0)])
    hup = voice(ramp(210, 260, 0.1), 0.1, "u", rng, breath=0.4)
    hup *= env([(0, 0), (0.01, 1.0), (0.1, 0)])
    return mix(0.5 * scuff, at(0.7 * hup / abs(hup).max(), 0.02))


@sound("player/land.wav", level=-20)
def land(rng):
    # aterrizaje: los dos pies a la vez, más peso y una nube de arena
    feet = mix(footstep(rng, 0.8), at(0.8 * footstep(rng, 0.9), 0.018))
    dust = band(noise(0.25, rng), lo=600, hi=5000) * env_exp(0.25, 0.06, attack=0.005)
    return mix(feet, 0.25 * dust / abs(dust).max())


# --------------------------------------------------------------------------
# Jetpack: llama más ligera y aguda que la del cohete
# --------------------------------------------------------------------------

def flame(rng, dur, rate=80):
    """Llama del jetpack: pulsos de combustión rápidos y soplo de gas."""
    pulses = np.zeros(n(dur))
    pos = 0.0
    while pos < dur:
        i = n(pos)
        b = lowpass(noise(0.008, rng), 1200) * env_exp(0.008, 0.002, attack=0.0003)
        pulses[i:i + len(b)] += b[:len(pulses) - i] * rng.uniform(0.5, 1.0)
        pos += rng.uniform(0.6, 1.4) / rate
    pulses = lowpass(pulses, 1800)
    gas = band(noise(dur, rng), lo=200, hi=2500)
    return mix(pulses / abs(pulses).max(), 0.6 * gas / abs(gas).max())


@sound("player/jetpack_loop.wav", level=-25, loop=True)
def jetpack_loop(rng):
    # bucle de 1 s mientras se mantiene el jetpack encendido
    return loop_crossfade(clip(flame(rng, 1.4), 1.5)[n(0.2):], 1.0, 0.15)


@sound("player/jetpack_start.wav", level=-21)
def jetpack_start(rng):
    # encendido: clic del interruptor, chispa ('pop') y la llama que prende
    d = 0.45
    pop = lowpass(friedlander(0.002, b=1.2, dur=0.03), 3000)
    fire = lowpass(flame(rng, d), ramp(400, 3500, d)) * env([(0, 0), (0.08, 1.0), (d, 0.7)])
    return mix(0.6 * click(rng, 2400), at(0.7 * pop, 0.03), at(fire, 0.04))


@sound("player/jetpack_stop.wav", level=-23)
def jetpack_stop(rng):
    # apagado: la llama se corta, un último petardeo y la válvula que sisea
    d = 0.3
    fire = flame(rng, d) * env([(0, 1.0), (0.08, 0.3), (d, 0)])
    hiss = band(noise(0.35, rng), lo=2500, hi=8000) * env([(0, 0), (0.03, 1.0), (0.35, 0)])
    pop = lowpass(friedlander(0.0015, b=1.2, dur=0.02), 2500)
    return mix(fire, at(0.5 * pop, 0.1), at(0.2 * hiss / abs(hiss).max(), 0.06))


@sound("player/jetpack_low_fuel.wav", level=-21)
def jetpack_low_fuel(rng):
    # aviso de combustible bajo: 'bip-bip' agudo de alarma de indicador, con un
    # petardeo de la llama entre medias. El depósito da para 2,5 s (100 de
    # combustible a JETPACK_FUEL_PER_SECOND = 40): conviene sonarlo una vez al
    # bajar del 25 % (~0,6 s de vuelo), o repetirlo cada 0,3 s hasta vaciarse.
    def beep(dur=0.06):
        tone = lowpass(osc(1975.5, dur, "square") + 0.5 * osc(2637.0, dur), 5000)
        return tone * env([(0, 0), (0.003, 1.0), (dur - 0.01, 0.9), (dur, 0)], dur)
    sputter = flame(rng, 0.05) * env([(0, 0), (0.005, 1.0), (0.05, 0)])
    return mix(beep(), at(0.4 * sputter, 0.06), at(beep(), 0.11))


@sound("player/jetpack_empty.wav", level=-22)
def jetpack_empty(rng):
    # sin combustible: tose unas veces cada vez más flojo y el gatillo hace
    # clic en vacío
    out = []
    for start, g in [(0.0, 1.0), (0.11, 0.7), (0.19, 0.45), (0.3, 0.25)]:
        cough = flame(rng, 0.06) * env([(0, 0), (0.005, 1.0), (0.06, 0)])
        out.append(at(g * cough, start))
    clicks = mix(at(click(rng, 1900), 0.45), at(0.9 * click(rng, 1850), 0.6))
    return mix(*out, 0.5 * clicks)


@sound("player/jetpack_refill.wav", level=-22)
def jetpack_refill(rng):
    # recarga: tapón que se abre, combustible que entra a borbotones y presión
    # que sube en el depósito
    glugs = []
    for k in range(5):
        d = 0.05
        f = rng.uniform(300, 380) * (1 + 0.12 * k)
        bubble = osc(ramp(f, f * 2.2, d), d) * env_exp(d, 0.015, attack=0.002)
        glugs.append(at(bubble, 0.05 + 0.075 * k))
    hiss = highpass(band(noise(0.5, rng), lo=1500, hi=7000), 1500)
    hiss *= env([(0, 0), (0.3, 0.4), (0.5, 0)])
    return mix(0.6 * click(rng, 1600), *[0.6 * g for g in glugs],
               at(0.25 * hiss / abs(hiss).max(), 0.3), at(0.6 * click(rng, 2200), 0.82))
