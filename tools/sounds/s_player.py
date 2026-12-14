"""Sonidos del jugador (assets/sounds/player/).

Las voces son sintéticas: un diente de sierra (las cuerdas vocales) filtrado por
los formantes de una vocal (synth.voice). Se mantienen cortas y algo
caricaturescas, a juego con el estilo cartoon de los sprites.
"""
import numpy as np

from synth import (sound, noise, env, env_exp, ramp, lowpass, mix, at, clip, t,
                   voice, grains)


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
