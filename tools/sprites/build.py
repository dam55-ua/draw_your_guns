#!/usr/bin/env python3
"""
Genera todos los sprites del juego.

    python3 tools/sprites/build.py                 # todo, escala por defecto (4x)
    python3 tools/sprites/build.py --scale 4       # exporta a 4 px por unidad
    python3 tools/sprites/build.py --only weapons  # solo rutas que contengan 'weapons'

Escribe:
    assets/source/<ruta>.svg   fuente vectorial (editable con Inkscape)
    assets/sprites/<ruta>.png  PNG RGBA listo para raylib

Requisitos: Python 3.8+, numpy, Pillow, rsvg-convert (librsvg) y la fuente
Lilita One instalada (assets/fonts/LilitaOne-Regular.ttf) para el logo.
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import core  # noqa: E402
import s_weapons, s_projectiles, s_structures, s_effects, s_events, s_ui  # noqa: E402,F401
import s_player, s_environment, s_jetpack  # noqa: E402,F401


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.normpath(os.path.join(HERE, "..", "..")))
    ap.add_argument("--scale", type=float, default=core.SCALE)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    src_dir = os.path.join(args.root, "assets", "source")
    png_dir = os.path.join(args.root, "assets", "sprites")
    n = 0
    for name, fn, w, h in core.REGISTRY:
        if args.only and args.only not in name:
            continue
        s = core.Sprite(w, h)
        fn(s)
        svg_path = os.path.join(src_dir, name + ".svg")
        png_path = os.path.join(png_dir, name + ".png")
        os.makedirs(os.path.dirname(svg_path), exist_ok=True)
        os.makedirs(os.path.dirname(png_path), exist_ok=True)
        with open(svg_path, "w", encoding="utf-8") as f:
            f.write(s.svg())
        z = min(args.scale, core.MAX_SCALE.get(name, args.scale))
        subprocess.run(["rsvg-convert", "-z", str(z), svg_path, "-o", png_path], check=True)
        n += 1
    # extras generados por código (metadatos, texturas por píxel...)
    for hook in core.POST_HOOKS:
        hook(args.root, args.scale, args.only)
    print(f"{n} sprites generados (escala {args.scale}x)")


if __name__ == "__main__":
    main()
