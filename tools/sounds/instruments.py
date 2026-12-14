"""Instrumentos para la música (estilo western) y un secuenciador sencillo.

    song = Song(bpm=80, bars=16)
    song.add(pluck(note("A3"), 1.0, rng), bar=0, beat=1.5)
    x = song.render()   # bucle exacto de bars compases: lo que pasa del final
                        # (notas largas, reverberación) vuelve a sonar al principio

Las notas se escriben como "A3", "C#4", "Bb2" (La3 = 220 Hz).
"""
import math

import numpy as np

from synth import (SR, n, t, osc, noise, env, env_exp, ramp, band, lowpass, mix,
                   convolve, room_ir)

_SEMI = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}


def note(name):
    """Frecuencia (Hz) de una nota como 'A4', 'C#5' o 'Bb3'."""
    semi = _SEMI[name[0]]
    rest = name[1:]
    while rest and rest[0] in "#b":
        semi += 1 if rest[0] == "#" else -1
        rest = rest[1:]
    return 440.0 * 2 ** ((semi + 12 * (int(rest) - 4)) / 12)


# --------------------------------------------------------------------------
# Instrumentos
# --------------------------------------------------------------------------

def pluck(freq, dur, rng, t60=1.5, bright=0.6, release=0.03):
    """Cuerda pulsada (Karplus-Strong): ruido que circula por una línea de retardo
    de un periodo y se suaviza en cada vuelta. Suena a guitarra/banjo.

    t60: segundos hasta apagarse 60 dB. bright: 1 = púa, 0 = dedo.
    """
    N = max(2, int(round(SR / freq - 0.5)))  # el promedio añade medio periodo
    total = n(dur)
    burst = rng.uniform(-1.0, 1.0, N)
    soft = 0.5 * (burst + np.roll(burst, 1))
    burst = bright * burst + (1 - bright) * soft
    burst -= burst.mean()  # sin continua: si no, cada nota da un 'golpe' grave
    g = 10 ** (-3 / (t60 * freq))  # pérdida por vuelta
    out = np.zeros(total + N + 1)
    out[1:N + 1] = burst
    for start in range(N + 1, len(out), N):  # cada bloque depende del anterior
        end = min(start + N, len(out))
        k = end - start
        out[start:end] = g * 0.5 * (out[start - N:start - N + k] + out[start - N - 1:start - N - 1 + k])
    out = out[1:total + 1]
    r = min(n(release), total)
    out[total - r:] *= np.linspace(1.0, 0.0, r)
    return out


def bass(freq, dur, rng):
    """Bajo: cuerda pulsada grave y apagada."""
    return lowpass(pluck(freq, dur, rng, t60=1.2, bright=0.2), 900)


def whistle(freq, dur, rng, vib=0.012):
    """Silbido: casi un seno puro con vibrato que entra tarde y algo de aire."""
    x = t(dur)
    depth = vib * np.clip((x - 0.15) / 0.2, 0.0, 1.0)
    f = freq * (1 + depth * np.sin(2 * math.pi * 5.5 * x))
    tone = osc(f, dur) + 0.08 * osc(2 * f, dur)
    air = band(noise(dur, rng), lo=freq * 0.8, hi=freq * 2.5) * 0.12
    a, r = min(0.04, dur / 3), min(0.08, dur / 3)
    return (tone + air) * env([(0, 0), (a, 1.0), (dur - r, 0.85), (dur, 0)], dur)


def trumpet(freq, dur, rng):
    """Trompeta de mariachi/spaghetti western: dos dientes de sierra un poco
    desafinados, con el filtro que se abre al atacar (el 'blaa') y vibrato."""
    x = t(dur)
    depth = 0.01 * np.clip((x - 0.12) / 0.15, 0.0, 1.0)
    f = freq * (1 + depth * np.sin(2 * math.pi * 6 * x))
    tone = osc(f, dur, "saw") + osc(f * 1.004, dur, "saw")
    cut = env([(0, 600), (0.04, 4500), (0.2, 2600), (dur, 2200)], dur)
    tone = lowpass(lowpass(tone, cut), cut)
    breath = band(noise(dur, rng), lo=1500, hi=6000) * env_exp(dur, 0.05) * 0.15
    a, r = min(0.025, dur / 4), min(0.06, dur / 3)
    return (tone / 2 + breath) * env([(0, 0), (a, 1.0), (dur - r, 0.8), (dur, 0)], dur)


def tom(rng, f0=110, dur=0.35):
    """Timbal grave (tom): cuero que cae un poco de tono, con algo de golpe."""
    body = osc(ramp(f0 * 1.4, f0, dur), dur) * env_exp(dur, 0.12, attack=0.001)
    hit = lowpass(noise(0.03, rng), 1500) * env_exp(0.03, 0.006)
    return mix(body, 0.4 * hit)


def snare(rng, dur=0.18, tau=0.05):
    """Caja con escobillas: ruido de banda media-alta y un poco de cuerpo."""
    hiss = band(noise(dur, rng), lo=1800, hi=9000) * env_exp(dur, tau, attack=0.002)
    body = osc(190, dur) * env_exp(dur, 0.02)
    return mix(hiss, 0.3 * body)


def shaker(rng, dur=0.06):
    """Maraca/shaker suave."""
    return band(noise(dur, rng), lo=4000, hi=12000) * env(
        [(0, 0), (dur * 0.3, 1.0), (dur, 0)], dur)


# --------------------------------------------------------------------------
# Orquesta de guerra
# --------------------------------------------------------------------------

def ensemble(freq, dur, voices=3, detune=0.006):
    """Varios dientes de sierra un poco desafinados: suena a sección (varios
    músicos tocando la misma nota), no a un solo sintetizador."""
    out = np.zeros(n(dur))
    for k in range(voices):
        d = 1 + detune * (k - (voices - 1) / 2)
        out += osc(freq * d, dur, "saw", phase=1.7 * k)
    return out / voices


def strings_stacc(freq, dur, rng):
    """Cuerdas graves en staccato (el ostinato que empuja en la música bélica)."""
    tone = lowpass(ensemble(freq, dur, 4, 0.008), 1400)
    bow = band(noise(dur, rng), lo=1500, hi=5000) * env_exp(dur, 0.015) * 0.1
    return (tone + bow) * env([(0, 0), (0.008, 1.0), (dur * 0.6, 0.5), (dur, 0)], dur)


def pad(freqs, dur):
    """Acorde sostenido de cuerdas: entra y sale despacio."""
    x = mix(*[ensemble(f, dur, 3, 0.01) for f in freqs])
    x = lowpass(lowpass(x, 1100), 1100)
    a = min(0.6, dur / 3)
    return x * env([(0, 0), (a, 1.0), (dur - a, 1.0), (dur, 0)], dur)


def brass(freq, dur, rng):
    """Trompas/metales: sección grave y redonda; el filtro se abre al atacar."""
    x = t(dur)
    depth = 0.004 * np.clip((x - 0.25) / 0.3, 0.0, 1.0)
    f = freq * (1 + depth * np.sin(2 * math.pi * 5 * x))
    cut = env([(0, 300), (0.07, 2400), (0.3, 1500), (dur, 1300)], dur)
    tone = lowpass(lowpass(ensemble(f, dur, 3, 0.005), cut), cut)
    a, r = min(0.05, dur / 4), min(0.12, dur / 3)
    return tone * env([(0, 0), (a, 1.0), (dur - r, 0.85), (dur, 0)], dur)


def war_snare(rng, dur=0.25, tau=0.06):
    """Caja militar: parche tenso (tono corto) y bordones que chisporrotean."""
    head = (osc(ramp(330, 250, dur), dur) + 0.5 * osc(ramp(560, 480, dur), dur)) \
        * env_exp(dur, 0.018, attack=0.0005)
    wires = band(noise(dur, rng), lo=2000, hi=10000) * env_exp(dur, tau, attack=0.0005)
    return mix(0.5 * head, wires)


def snare_roll(rng, dur, rate=24, start=0.25, end=1.0):
    """Redoble: golpes muy seguidos que crecen (crescendo) hacia el final."""
    out = np.zeros(n(dur) + n(0.3))
    hits = int(dur * rate)
    for k in range(hits):
        g = start + (end - start) * k / max(1, hits - 1)
        i = n(k / rate)
        h = war_snare(rng, 0.12, 0.03) * g * rng.uniform(0.85, 1.0)
        out[i:i + len(h)] += h
    return out


def bass_drum(rng, dur=0.6):
    """Bombo de banda militar: golpe de aire grave y largo, sin 'click' de bombo pop."""
    boom = lowpass(noise(dur, rng), 120) * env_exp(dur, 0.18, attack=0.004)
    boom /= max(abs(boom).max(), 1e-9)
    beater = lowpass(noise(0.03, rng), 800) * env_exp(0.03, 0.008)
    return mix(boom, 0.25 * beater)


def timpani(freq, rng, dur=1.6):
    """Timbal afinado: parciales casi armónicos del parche con caída larga."""
    ratios = [1.0, 1.5, 1.98, 2.44]
    taus = [0.6, 0.35, 0.25, 0.15]
    amps = [1.0, 0.5, 0.3, 0.15]
    out = np.zeros(n(dur))
    for r, tau, a in zip(ratios, taus, amps):
        out += a * osc(freq * r, dur) * env_exp(dur, tau, attack=0.003)
    hit = lowpass(noise(0.05, rng), 2000) * env_exp(0.05, 0.01)
    return mix(out / 2, 0.3 * hit)


def crash(rng, dur=2.5):
    """Platillo de choque: ruido agudo con caída larga."""
    return band(noise(dur, rng), lo=3500, hi=14000) * env_exp(dur, 0.6, attack=0.002)


# --------------------------------------------------------------------------
# Secuenciador
# --------------------------------------------------------------------------

class Song:
    def __init__(self, bpm, bars, beats=4, reverb=0.25, tail=2.5):
        self.beat = 60.0 / bpm
        self.beats = beats
        self.length = n(bars * beats * self.beat)
        self.reverb = reverb
        self.buf = np.zeros(self.length + n(tail) + 1)

    def at(self, bar, beat=0.0):
        """Posición en segundos del tiempo 'beat' (desde 0) del compás 'bar' (desde 0)."""
        return (bar * self.beats + beat) * self.beat

    def add(self, x, bar, beat=0.0, gain=1.0):
        i = n(self.at(bar, beat))
        if i + len(x) > len(self.buf):
            self.buf = np.concatenate([self.buf, np.zeros(i + len(x) - len(self.buf))])
        self.buf[i:i + len(x)] += gain * x

    def render(self, rng, loop=True):
        """Añade una reverberación de sala y pliega lo que sobra tras el último
        compás sobre el principio: el bucle empalma sin cortes ni clics.
        Con loop=False (piezas que suenan una vez, como la de victoria) no se
        pliega: se devuelve todo, con la cola final."""
        x = self.buf
        if self.reverb:
            wet = convolve(x, room_ir(rng, 1.6, 0.35, bright=5000, dark=600))
            x = mix(x, self.reverb * wet * np.abs(x).max() / max(np.abs(wet).max(), 1e-12))
        if not loop:
            return x
        out = x[:self.length].copy()
        rest = x[self.length:]
        while len(rest):  # lo que sobra puede ocupar más de una vuelta
            k = min(len(rest), self.length)
            out[:k] += rest[:k]
            rest = rest[k:]
        return out
