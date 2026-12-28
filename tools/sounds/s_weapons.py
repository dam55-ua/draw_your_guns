"""Disparos y lanzamientos (assets/sounds/weapons/).

Cada disparo se monta por capas, como en el diseño de sonido de videojuegos:

  1. transitorio: onda de choque del fogonazo (Friedlander, forma de 'N', ~1 ms).
     Sin tono: es lo que evita que suene a tambor.
  2. cuerpo: ráfaga de ruido de banda ancha de pocas decenas de ms, saturada
     (las grabaciones reales de disparos siempre saturan el micrófono).
  3. graves: ruido filtrado paso bajo, no un seno (un seno que baja de tono es
     justo un bombo).
  4. mecánica: piezas metálicas (corredera, cerrojo) con síntesis modal.
  5. cola: el espacio. El juego es un desierto del oeste, así que reflexiones
     tempranas, una cola difusa corta y ecos discretos de las paredes del cañón.
"""
import numpy as np

from synth import (sound, n, osc, noise, env, env_exp, ramp, band, lowpass, highpass,
                   mix, at, clip, friedlander, modal, grains, room_ir, space,
                   loop_crossfade, resonator)

# Reflexiones de un cañón del oeste: (retardo s, ganancia, corte Hz)
CANYON = [(0.013, 0.30, 6000), (0.027, 0.22, 4500), (0.046, 0.16, 3500),
          (0.21, 0.18, 2200), (0.37, 0.10, 1500)]


def blast(rng, T, body_dur, body_tau, low_cut, low_tau, lo=150, hi=11000, drive=4.0,
          low_gain=0.9):
    """Detonación seca: onda de choque + cuerpo de ruido + graves de ruido filtrado."""
    shock = friedlander(T, b=1.3)
    body = band(noise(body_dur, rng), lo=lo, hi=hi) * env_exp(body_dur, body_tau, attack=0.0003)
    low = lowpass(noise(low_tau * 6, rng), low_cut) * env_exp(low_tau * 6, low_tau, attack=0.001)
    low *= 1.0 / max(abs(low).max(), 1e-9)
    return clip(mix(1.0 * shock, 0.8 * body, low_gain * low), drive)


def metal_click(scale=1.0, dur=0.05):
    """Clic metálico (corredera, cerrojo): parciales inarmónicos muy cortos."""
    f = [1830 * scale, 3070 * scale, 4520 * scale, 6890 * scale]
    return modal(f, [0.006, 0.004, 0.003, 0.002], [1.0, 0.7, 0.5, 0.35], dur)


def metal_hit(rng, f0, ring=0.05, dur=0.3, tick=0.6):
    """Golpe de acero contra acero: un 'tic' de impacto muy corto y parciales
    inarmónicos (los de una barra libre y alguno más) que siguen sonando unas
    decenas de ms. Esa resonancia es lo que lo hace metálico: si los parciales
    se apagan en 2-5 ms suena a madera o a hueso."""
    ratios = [1.0, 1.52, 2.33, 2.76, 3.91, 5.40, 6.87, 8.93]
    freqs = [f0 * r * (1 + 0.008 * rng.standard_normal()) for r in ratios]
    taus = [ring / (1 + 0.2 * i) for i in range(len(ratios))]
    amps = [1.0 / (1 + 0.35 * i) for i in range(len(ratios))]
    ring_part = modal(freqs, taus, amps, dur)
    ring_part /= abs(ring_part).max()
    impact = band(noise(0.006, rng), lo=3000) * env_exp(0.006, 0.0007, attack=0.0001)
    return mix(tick * impact, ring_part)


def outdoor(rng, dry, tail_dur, tau, wet=0.45, reflections=CANYON):
    return space(dry, room_ir(rng, tail_dur, tau, bright=6000, dark=500), wet, reflections)


@sound("weapons/pistol_shot.wav", level=-14)
def pistol_shot(rng):
    dry = blast(rng, T=0.0008, body_dur=0.08, body_tau=0.012, low_cut=260, low_tau=0.025)
    # la corredera retrocede y vuelve justo después del disparo
    mech = mix(at(metal_click(1.0), 0.045), at(0.7 * metal_click(1.15), 0.085))
    return outdoor(rng, mix(dry, 0.12 * mech), 0.9, 0.18)


@sound("weapons/shotgun_shot.wav", level=-16)
def shotgun_shot(rng):
    # Ajustado a una grabación de referencia: el estampido satura y los graves
    # (20-300 Hz) se mantienen fuertes ~0,6 s y se apagan en ~1,8 s; encima, los
    # ecos del terreno llegan como muchos golpecitos sueltos que se van
    # espaciando, y los agudos desaparecen antes (~0,6 s).
    dry = blast(rng, T=0.0016, body_dur=0.16, body_tau=0.03, low_cut=180, low_tau=0.06,
                lo=90, hi=9000, drive=6.0, low_gain=1.2)
    d = 2.0
    boom = lowpass(noise(d, rng), ramp(400, 120, d)) * env(
        [(0, 0), (0.01, 1.0), (0.55, 0.55), (1.0, 0.15), (d, 0)])
    boom /= abs(boom).max()
    mids = band(noise(d, rng), lo=400, hi=9000) * env_exp(d, 0.18, attack=0.002)
    mids /= abs(mids).max()
    rolling = grains(rng, d, 160, 0.04, 1.3, 0.03, 150, 3000, 0.008, curve=1.7,
                     amp=(0.15, 1.0))
    rolling /= abs(rolling).max()
    body = clip(mix(dry, 0.9 * boom, 0.35 * mids, 0.35 * rolling), 3.0)
    return outdoor(rng, body, 1.4, 0.3, wet=0.35)


def chk(rng, dur=0.04, clicks=9, bright=0.7):
    """Un 'chk' de corredera: no es un golpe limpio sino una ráfaga de 30-40 ms
    con muchos microimpactos de metal (1,5-12 kHz) y alguna resonancia corta."""
    out = mix(*[at(rng.uniform(0.25, 1.0) * (1 - k / (clicks + 2)) *
                   band(noise(0.012, rng), lo=1000, hi=12000 * bright) *
                   env_exp(0.012, rng.uniform(0.0012, 0.003), attack=0.0001),
                   dur * (k / clicks) ** 1.5) for k in range(clicks)])
    bed = band(noise(dur, rng), lo=1500, hi=8000) * env([(0, 1.0), (dur, 0)])
    out = mix(out, 0.15 * bed)
    if clicks >= 8:  # solo los golpes fuertes hacen resonar la pieza
        ring = modal([2000, 2230, 5400], [0.015, 0.012, 0.01], [0.3, 0.25, 0.2], dur + 0.03)
        out = mix(out, 0.25 * ring * abs(out).max())
    return out


@sound("weapons/shotgun_pump.wav", level=-18)
def shotgun_pump(rng):
    # Ajustado a una grabación de referencia (0,6 s): un par de traqueteos al
    # coger el arma, un clic al empezar a tirar, roce de la corredera, el primer
    # 'CHK' fuerte (atrás), un clic suave y el segundo 'CHK' (adelante), 250 ms
    # después del primero. Lo fuerte está entre 2 y 7 kHz.
    d = 0.09
    jitter = abs(lowpass(noise(d, rng), 300))
    scrape = band(noise(d, rng), lo=1500, hi=10000) * jitter / jitter.max()
    scrape *= env([(0, 0.6), (0.02, 1.0), (d, 0.3)])
    settle = band(noise(0.15, rng), lo=1000, hi=7000) * env_exp(0.15, 0.025)
    dry = mix(
        at(0.15 * chk(rng, 0.02, 4), 0.0),        # traqueteo al cogerla
        at(0.12 * chk(rng, 0.02, 4), 0.07),
        at(0.35 * chk(rng, 0.01, 3), 0.17),       # empieza a tirar
        at(0.08 * scrape, 0.18),                  # roce de la corredera
        at(1.0 * chk(rng, 0.04, 10), 0.27),       # CHK (atrás)
        at(0.1 * settle, 0.31),
        at(0.1 * chk(rng, 0.008, 2), 0.44),
        at(0.95 * chk(rng, 0.038, 10, 0.85), 0.52),  # CHK (adelante)
    )
    # una pizca de sala corta (en la referencia los golpes no suenan 'en el vacío')
    return space(dry, room_ir(rng, 0.15, 0.035, bright=7000, dark=1500), wet=0.25)


@sound("weapons/sniper_shot.wav", level=-10)
def sniper_shot(rng):
    # 1) chasquido supersónico: la onda en 'N' de la propia bala llega antes que el
    #    fogonazo; en un rifle es fuerte y muy agudo (la pistola no lo tiene)
    crack = clip(highpass(friedlander(0.0005, b=0.8), 1500), 3.0)
    # 2) fogonazo de rifle: mucha más pólvora que la pistola, así que la onda de
    #    choque dura más y hay un golpe de medios-graves (80-500 Hz) que empuja
    dry = blast(rng, T=0.0025, body_dur=0.22, body_tau=0.035, low_cut=160, low_tau=0.07,
                lo=80, hi=12000, drive=8.0, low_gain=1.6)
    punch = band(noise(0.25, rng), lo=80, hi=500) * env_exp(0.25, 0.05, attack=0.0005)
    punch /= abs(punch).max()
    shot = clip(mix(1.2 * crack, at(mix(dry, punch), 0.004)), 3.0)
    # 3) 'trueno': al aire libre, un rifle deja un retumbo grave que crece y se
    #    apaga durante más de un segundo (los ecos del terreno se solapan)
    d = 1.8
    thunder = lowpass(noise(d, rng), ramp(1200, 250, d)) * env(
        [(0, 0), (0.12, 1.0), (0.5, 0.5), (d, 0)])
    thunder /= abs(thunder).max()
    # 4) cerrojo al recargar, lejos del disparo
    bolt = mix(at(metal_hit(rng, 1100, ring=0.04), 0.75),
               at(0.8 * metal_hit(rng, 1400, ring=0.05), 0.88))
    echoes = [(0.013, 0.35, 7000), (0.03, 0.28, 5000), (0.21, 0.3, 2500),
              (0.45, 0.2, 1500), (0.8, 0.1, 900)]
    return mix(outdoor(rng, shot, 2.0, 0.5, wet=0.5, reflections=echoes),
               at(0.3 * thunder, 0.05), 0.04 * bolt)


@sound("weapons/bazooka_launch.wav", level=-14)
def bazooka_launch(rng):
    # 1) carga de expulsión: golpe de aire grave (onda de choque más lenta)
    pop = blast(rng, T=0.004, body_dur=0.12, body_tau=0.03, low_cut=150, low_tau=0.05,
                lo=60, hi=7000, drive=3.0)
    # 2) el motor del cohete prende: rugido de ruido con aleteo que se aleja
    d = 1.1
    wobble = lowpass(noise(d, rng), 40)
    flutter = 1 + 0.35 * wobble / abs(wobble).max()
    roar = lowpass(highpass(noise(d, rng), 250), ramp(5000, 1200, d)) * flutter
    roar *= env([(0, 0), (0.03, 1.0), (0.25, 0.8), (d, 0)])
    return outdoor(rng, mix(pop, at(0.7 * clip(roar, 1.5), 0.02)), 1.0, 0.25, wet=0.4)


@sound("weapons/grenade_throw.wav", level=-22)
def grenade_throw(rng):
    # anilla: tintineo metálico; palanca que salta; y el brazo al lanzar
    pin = modal([2350, 3820, 5610, 7940], [0.05, 0.035, 0.02, 0.012],
                [1.0, 0.6, 0.4, 0.2], 0.12)
    spoon = metal_click(1.4, 0.03)
    d = 0.35
    whoosh = lowpass(highpass(noise(d, rng), ramp(400, 900, d)), ramp(1500, 4500, d))
    whoosh *= env([(0, 0), (0.18, 1.0), (d, 0)])
    return mix(0.5 * pin, at(0.35 * spoon, 0.09), at(1.2 * whoosh, 0.11))


# --------------------------------------------------------------------------
# Proyectiles en vuelo, granada y manejo del arma
# --------------------------------------------------------------------------

@sound("weapons/rocket_loop.wav", level=-22, loop=True)
def rocket_loop(rng):
    # motor del cohete en vuelo (bucle de 1 s). Un motor no es ruido blanco:
    # 1) combustión: pulsos graves irregulares (~55 por segundo) que dan el
    #    'petardeo' ronco;
    # 2) rugido de la llama: ruido grave-medio (80-700 Hz);
    # 3) un silbido suave del chorro de gas, que se mueve un poco.
    # Se genera algo más largo y se funde el final con el principio.
    d = 1.4
    pulses = np.zeros(n(d))
    pos = 0.0
    while pos < d:
        i = n(pos)
        burst = lowpass(noise(0.012, rng), 500) * env_exp(0.012, 0.003, attack=0.0005)
        pulses[i:i + len(burst)] += burst[:len(pulses) - i] * rng.uniform(0.5, 1.0)
        pos += rng.uniform(0.6, 1.4) / 55
    pulses = lowpass(pulses, 900)
    roar = band(noise(d, rng), lo=80, hi=700)
    whistle = resonator(noise(d, rng), 1150, 60)
    x = mix(pulses / abs(pulses).max(), 0.55 * roar / abs(roar).max(),
            0.12 * whistle / abs(whistle).max())
    x = clip(x, 1.8)
    return loop_crossfade(x[n(0.2):], 1.0, 0.15)  # se descarta el arranque del filtro


@sound("weapons/grenade_bounce.wav", level=-21)
def grenade_bounce(rng):
    # granada de hierro que golpea el suelo: 'clonc' metálico apagado por la
    # tierra, golpe sordo y un poco de arenilla
    clank = metal_hit(rng, 820, ring=0.018, dur=0.15, tick=0.4)
    thud = lowpass(noise(0.1, rng), 400) * env_exp(0.1, 0.015, attack=0.0005)
    dirt = grains(rng, 0.2, 10, 0.0, 0.12, 0.012, 600, 5000, 0.003)
    return mix(0.7 * clank, 0.8 * thud / abs(thud).max(), 0.25 * dirt)


@sound("weapons/grenade_fuse.wav", level=-24)
def grenade_fuse(rng):
    # mecha de 3 s (GRENADE_FUSE_SECONDS): siseo con chispas que chisporrotean,
    # algo más intenso al final
    d = 3.0
    sizzle = band(noise(d, rng), lo=2500, hi=10000)
    flick = np.abs(lowpass(noise(d, rng), 120))
    sizzle *= 0.6 + 0.4 * flick / flick.max()
    sparks = grains(rng, d, 160, 0.0, d, 0.006, 3000, 12000, 0.0015, curve=0.9)
    x = mix(sizzle / abs(sizzle).max(), 0.6 * sparks / abs(sparks).max())
    return x * env([(0, 0.6), (0.02, 0.8), (2.5, 0.9), (2.95, 1.0), (d, 0)], d)


@sound("weapons/aim_charge.wav", level=-26, loop=True)
def aim_charge(rng):
    # tensión al apuntar (bucle exacto de 1 s). La potencia depende de cuánto se
    # arrastra el ratón: en el juego, subir el tono con la potencia
    # (SetMusicPitch(m, 1.0 + potencia / MAX_POWER)). Frecuencias con un número
    # entero de ciclos por segundo, así el bucle cierra sin corte.
    d = 1.0
    hum = lowpass(osc(220, d, "saw"), 1200) + 0.5 * osc(440, d) + 0.2 * osc(660, d)
    trem = 1 + 0.4 * osc(12, d)
    x = lowpass(np.concatenate([hum * trem] * 2), 2500)[n(d):]
    # el bucle es exacto; se gira para que el empalme no caiga justo en el
    # salto del diente de sierra (así la comprobación del empalme es fiable)
    return np.roll(x, -50)


@sound("weapons/weapon_draw.wav", level=-21)
def weapon_draw(rng):
    # sacar el arma al empezar el turno: roce de la funda y el percutor que se
    # amartilla ('cli-clac')
    d = 0.1
    swish = band(noise(d, rng), lo=1200, hi=7000) * env([(0, 0.3), (0.04, 1.0), (d, 0)])
    cock = mix(metal_hit(rng, 1900, ring=0.012, dur=0.08),
               at(0.8 * metal_hit(rng, 2700, ring=0.01, dur=0.08), 0.05))
    return mix(0.35 * swish, at(cock, 0.08))


@sound("weapons/sniper_whizz.wav", level=-20)
def sniper_whizz(rng):
    # bala que pasa cerca: chasquido supersónico y silbido que cae de tono
    # al alejarse (efecto Doppler)
    d = 0.3
    crack = highpass(friedlander(0.0004, b=0.8), 1500)
    whizz = band(noise(d, rng), lo=600, hi=9000)
    whizz = lowpass(highpass(whizz, ramp(3500, 900, d)), ramp(7000, 2000, d))
    whizz *= env([(0, 0.2), (0.03, 1.0), (d, 0)])
    return mix(0.9 * crack, at(0.8 * whizz / abs(whizz).max(), 0.002))
