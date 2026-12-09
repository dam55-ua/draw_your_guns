"""Jetpack: mochila (detrás del cuerpo), correa (delante), llama animada e interfaz.

player/jetpack.png y player/jetpack_correa.png usan el mismo lienzo que un
fotograma del personaje (48x64 u, mirando a la derecha): se dibujan en la misma
posición que el fotograma. Orden: jetpack -> personaje -> correa.
Para que siga el balanceo de la animación, desplazar en Y por
(heads[i].y - 18).
"""
import json
import os
import random
from core import *
import s_player

FW, FH = s_player.FW, s_player.FH
W = OWS
NOZZLES = [(10.5, 53.0), (6.5, 51.0)]          # boca delantera y trasera (u del fotograma)
TANK = dict(ramp="red", base="r2", dark="r1", light="r3")
TANK_B = dict(ramp="red", base="r1", dark="#6a1522", light="r2")
STEEL = dict(ramp="metal", base="m3", dark="m2", light="m4")
STEEL_D = dict(ramp="metal", base="m2", dark="m1", light="m3")


def tank(s, x, y, w, h, colors, steel):
    body = rect(x, y, w, h, w / 2)
    s.toon(body, shade=(1.0, 0), hl=0.6, w=W, **colors)
    s.toon(path(f"M{x},{y + w / 2} Q{x},{y} {x + w / 2},{y} Q{x + w},{y} {x + w},{y + w / 2} "
                f"L{x + w},{y + w * 0.75} L{x},{y + w * 0.75} Z"), shade=(0.8, 0), hl=0.5, w=W, **steel)
    s.toon(rect(x - 0.3, y + h * 0.55, w + 0.6, 2.2, 0.6), "gold", shade=(0, 0.6), hl=0.3, w=0.8)
    # tobera
    nx = x + w / 2
    s.toon(path(f"M{nx - 2.2},{y + h - 0.6} L{nx + 2.2},{y + h - 0.6} L{nx + 3},{y + h + 4} "
                f"L{nx - 3},{y + h + 4} Z"), shade=(0.8, 0), hl=0.4, w=W, **steel)
    s.fill(ellipse(nx, y + h + 4, 2.6, 0.7), "m1")


def pack(s):
    # depósito trasero (asoma por detrás, más oscuro)
    tank(s, 3.4, 25.4, 6.4, 21.4, TANK_B, STEEL_D)
    # depósito delantero
    tank(s, 7, 27.6, 7.2, 21.2, TANK, STEEL)
    s.line(path("M9,33.6 L9,42"), "r4", 0.8, opacity=0.8)            # brillo vertical
    # placa de unión con la espalda
    s.toon(rect(12.6, 30, 4.4, 14, 1.4), shade=(0.6, 0), hl=0.4, w=W, **STEEL_D)
    for y in (32.6, 41.4):
        s.fill(circle(14.8, y, 0.6), "m4")
    # tubo entre los depósitos
    s.line(path("M8.6,27.8 Q9.6,23.6 12.6,25.4 Q14,26.2 14.2,30"), OUT, 2.6)
    s.line(path("M8.6,27.8 Q9.6,23.6 12.6,25.4 Q14,26.2 14.2,30"), "m3", 1.2)


@sprite("player/jetpack", FW, FH)
def jetpack(s):
    pack(s)


@sprite("player/jetpack_correa", FW, FH)
def jetpack_correa(s):
    strap = path("M16.4,28.6 Q19.8,28 21.4,29.2 L21.6,43.4 L18.2,43.4 L18,31 Q17,30.6 16.4,30.4 Z")
    s.toon(strap, "wood", base="w1", dark="d1", light="w2", shade=(0.6, 0), hl=0.3, w=W)
    s.toon(rect(18, 35.6, 4, 3.2, 0.6), "metal_l", shade=(0.4, 0.4), hl=0.3, w=0.8)
    s.fill(rect(19.2, 36.6, 1.6, 1.2), "m2")


# ------------------------------------------------------------ llama ---------
FLW, FLH = 12, 22
FLAME_ORIGIN = (6, 0.5)      # punto que va sobre la boca de la tobera


def flame_frame(s, length, wob, seed):
    rnd = random.Random(seed)
    cx, top = FLAME_ORIGIN
    def tongue(half, L, dx):
        return path(f"M{cx - half},{top} Q{cx - half * 1.25 + dx},{top + L * 0.55} {cx + dx},{top + L} "
                    f"Q{cx + half * 1.25 + dx},{top + L * 0.55} {cx + half},{top} Z")
    outer = tongue(3.2, length, wob)
    s.fill(outer, "o2"); s.outline(outer, W)
    s.fill(tongue(2.2, length * 0.72, wob * 0.6), "y2")
    s.fill(tongue(1.2, length * 0.42, wob * 0.3), "y3")
    s.fill(ellipse(cx, top + 0.6, 1.6, 0.9), "white")
    for _ in range(2):                                             # chispas
        x, y = cx + rnd.uniform(-4.5, 4.5), top + length * rnd.uniform(0.6, 1.0)
        s.fill(circle(x, y, rnd.uniform(0.6, 0.9)), "y2")
        s.outline(circle(x, y, 0.8), 0.5)


FLAMES = [(14, 0.0, 1), (18.5, 0.8, 2), (16, -0.6, 3), (20, 0.3, 4)]
sheet("effects/jetpack_llama", FLW, FLH,
      [lambda s, a=a: flame_frame(s, *a) for a in FLAMES])


# ------------------------------------------------------------ interfaz ------
@sprite("ui/icono_jetpack", 24, 24)
def icono_jetpack(s):
    # vista frontal: dos depósitos con correas y llamas pequeñas
    for x in (6.6, 17.4):
        fl = path(f"M{x - 2},18.6 Q{x - 2.2},21 {x},23.4 Q{x + 2.2},21 {x + 2},18.6 Z")
        s.fill(fl, "o2"); s.outline(fl, 0.8)
        s.fill(path(f"M{x - 1},18.8 Q{x - 1},20.4 {x},21.6 Q{x + 1},20.4 {x + 1},18.8 Z"), "y2")
    s.toon(rect(9.6, 6, 4.8, 10.4, 1.2), shade=(0.6, 0), hl=0.4, w=W, **STEEL_D)
    for x in (2.6, 13.4):
        s.toon(rect(x, 2, 8, 15.6, 4), shade=(1, 0), hl=0.6, w=W, **TANK)
        s.toon(path(f"M{x},6 Q{x},2 {x + 4},2 Q{x + 8},2 {x + 8},6 L{x + 8},7 L{x},7 Z"),
               shade=(0.6, 0), hl=0.4, w=W, **STEEL)
        s.toon(rect(x - 0.3, 11.4, 8.6, 1.8, 0.5), "gold", shade=(0, 0.4), hl=0.2, w=0.7)
        s.toon(path(f"M{x + 2.4},17.2 L{x + 5.6},17.2 L{x + 6.2},19.2 L{x + 1.8},19.2 Z"),
               shade=(0.4, 0), hl=0, w=0.8, **STEEL)


@sprite("ui/barra_combustible_marco", 48, 10)
def barra_marco(s):
    """Marco de la barra de combustible. El relleno va en x 9..45, y 3..7 (u)."""
    s.toon(rect(6.6, 1.4, 40.4, 7.2, 3.6), shade=(0, 1), hl=0.5, w=W, **STEEL_D)
    s.fill(rect(8.6, 2.8, 36.8, 4.4, 2.2), "m1")
    # gota de combustible
    drop = path("M4.4,0.8 Q7.6,4.8 7.6,6.4 Q7.6,9.2 4.4,9.2 Q1.2,9.2 1.2,6.4 Q1.2,4.8 4.4,0.8 Z")
    s.toon(drop, "orange", base="o2", dark="o1", light="o3", shade=(0.6, 0.6), hl=0.4, w=W)
    s.fill(ellipse(3.4, 5.8, 0.7, 1.1), "white", opacity=0.9)


@sprite("ui/barra_combustible_relleno", 36, 4)
def barra_relleno(s):
    """Relleno estirable: recortar el ancho según el combustible restante."""
    g = s.lgrad([(0, "y2"), (0.5, "o3"), (1, "o2")])
    s.fill(rect(0, 0, 36, 4, 2), g)
    s.fill(rect(1.4, 0.7, 33.2, 0.9, 0.45), "y3", opacity=0.9)


# ------------------------------------------------------------ metadatos -----
def _post(root, scale, only):
    p = os.path.join(root, "assets", "sprites", "sprites.json")
    if not os.path.exists(p):
        return
    meta = json.load(open(p, encoding="utf-8"))
    meta["jetpack"] = {
        "back": "player/jetpack.png", "strap": "player/jetpack_correa.png",
        "size": [FW, FH], "draw_order": ["jetpack", "personaje", "correa"],
        "follow_body": "desplazar en Y por (heads[i].y - 18)",
        "nozzles": [list(n) for n in NOZZLES],
        "flame": {"file": "effects/jetpack_llama.png", "frame": [FLW, FLH],
                  "frames": len(FLAMES), "fps": 16, "origin": list(FLAME_ORIGIN)},
        "fuel_bar": {"frame": "ui/barra_combustible_marco.png",
                     "fill": "ui/barra_combustible_relleno.png", "fill_offset": [9, 3]},
        "icon": "ui/icono_jetpack.png",
    }
    json.dump(meta, open(p, "w", encoding="utf-8"), indent=2, ensure_ascii=False)


POST_HOOKS.append(_post)
