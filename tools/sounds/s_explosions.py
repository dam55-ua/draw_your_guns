"""Explosiones e impactos (assets/sounds/explosions/, assets/sounds/impacts/).

Capas de una explosión (diseño de sonido de cine y videojuegos):

  1. onda de choque: Friedlander con una fase positiva de decenas de ms (el
     'empujón' de aire), sin tono.
  2. cuerpo: ruido de banda ancha con un filtro que se cierra rápido (el
     fogonazo es brillante y en seguida se vuelve sordo).
  3. chisporroteo: granos cortos y agudos muy densos al principio.
  4. graves: retumbo de ruido por debajo de ~150 Hz, que dura más que el resto.
  5. escombros: granos más graves y espaciados que caen durante 1-2 s.
  6. espacio: cola difusa y eco del cañón, comunes a todas las capas para que
     suenen como un solo evento.
"""
from synth import (sound, noise, env_exp, ramp, band, lowpass, mix, clip, modal,
                   friedlander, grains, room_ir, space)


def explosion(rng, dur, T, body_tau, cut0, cut1, sub_tau, crackles, debris, tail_dur,
              tail_tau, drive):
    shock = friedlander(T, b=1.2, dur=min(dur, 10 * T))
    body = lowpass(noise(dur, rng), ramp(cut0, cut1, dur)) * env_exp(dur, body_tau, attack=0.001)
    body /= abs(body).max()
    sub = band(noise(dur, rng), lo=35, hi=150) * env_exp(dur, sub_tau, attack=0.01)
    sub /= abs(sub).max()
    crackle = grains(rng, dur, crackles, 0.0, 0.35 * dur, 0.004, 2500, 12000, 0.0012,
                     curve=2.5)
    rubble = grains(rng, dur, debris, 0.15 * dur, 0.95 * dur, 0.025, 300, 3500, 0.007,
                    curve=1.4, amp=(0.1, 0.6))
    dry = clip(mix(1.0 * shock, 0.9 * body, 0.8 * sub), drive)
    dry = mix(dry, 0.35 * crackle, 0.25 * rubble)
    echoes = [(0.03, 0.25, 3000), (0.07, 0.18, 2000), (0.33, 0.2, 900), (0.6, 0.1, 600)]
    return space(dry, room_ir(rng, tail_dur, tail_tau, bright=4000, dark=250), 0.6, echoes)


@sound("explosions/small.wav", level=-14)
def small(rng):
    # pistola, escopeta y francotirador: estallido seco y corto
    return explosion(rng, dur=0.9, T=0.006, body_tau=0.08, cut0=7000, cut1=500,
                     sub_tau=0.15, crackles=120, debris=25, tail_dur=0.9, tail_tau=0.2,
                     drive=3.5)


@sound("explosions/large.wav", level=-11)
def large(rng):
    # bazooka y granada: empujón de aire grave, retumbo largo y escombros
    return explosion(rng, dur=2.6, T=0.02, body_tau=0.3, cut0=6000, cut1=200,
                     sub_tau=0.5, crackles=350, debris=90, tail_dur=1.8, tail_tau=0.45,
                     drive=4.0)


@sound("explosions/level3.wav", level=-13)
def level3(rng):
    # capa extra para disparos a potencia 3: se reproduce a la vez que la
    # explosión normal y le da un golpe grave más contundente.
    # Ojo: solo con sub-graves (<90 Hz) los altavoces de un portátil no lo
    # reproducen y queda un soplo. Por eso lleva un golpe con cuerpo en
    # 60-250 Hz y se satura: la saturación crea armónicos (120, 180, 240 Hz...)
    # que sí se oyen en altavoces pequeños y hacen que el cerebro 'oiga' el grave.
    d = 1.4
    shock = friedlander(0.04, b=1.0, dur=0.4)
    punch = band(noise(d, rng), lo=60, hi=250) * env_exp(d, 0.15, attack=0.003)
    sub = band(noise(d, rng), lo=35, hi=90) * env_exp(d, 0.35, attack=0.01)
    x = mix(1.0 * shock, punch / abs(punch).max(), 0.7 * sub / abs(sub).max())
    return lowpass(clip(x, 4.0), 1500)  # sin el siseo que deja la saturación


@sound("explosions/terrain_debris.wav", level=-19)
def terrain_debris(rng):
    # tierra y piedras que caen al romperse el terreno: granos graves cada vez
    # más espaciados y un rumor de arena
    d = 1.3
    stones = grains(rng, d, 70, 0.0, 1.1, 0.03, 200, 2500, 0.008, curve=1.8,
                    amp=(0.2, 1.0))
    sand = band(noise(d, rng), lo=400, hi=5000) * env_exp(d, 0.35, attack=0.02)
    return mix(stones / abs(stones).max(), 0.3 * sand / abs(sand).max())


@sound("impacts/bullet_ground.wav", level=-18)
def bullet_ground(rng):
    # bala contra la tierra: golpe seco y una salpicadura de arena
    thud = lowpass(noise(0.08, rng), 700) * env_exp(0.08, 0.01, attack=0.0003)
    spray = band(noise(0.25, rng), lo=800, hi=7000) * env_exp(0.25, 0.05, attack=0.002)
    dirt = grains(rng, 0.3, 14, 0.02, 0.25, 0.01, 500, 4000, 0.003)
    return mix(thud / abs(thud).max(), 0.5 * spray / abs(spray).max(), 0.3 * dirt)


@sound("impacts/bullet_structure.wav", level=-18)
def bullet_structure(rng):
    # bala contra un tablón: chasquido, golpe de madera y astillas
    snap = band(noise(0.01, rng), lo=2500) * env_exp(0.01, 0.0015, attack=0.0002)
    knock = modal([420, 980, 1650, 2700], [0.03, 0.02, 0.012, 0.007],
                  [1.0, 0.6, 0.35, 0.2], 0.15)
    splinters = grains(rng, 0.25, 18, 0.005, 0.15, 0.008, 2000, 9000, 0.002)
    return mix(0.8 * snap, knock / abs(knock).max(), 0.35 * splinters)
