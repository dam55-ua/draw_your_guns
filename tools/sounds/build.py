#!/usr/bin/env python3
"""
Genera todos los sonidos del juego.

    python3 tools/sounds/build.py             # todo
    python3 tools/sounds/build.py --only ui   # solo las rutas que contengan "ui"

Escribe assets/sounds/<ruta> (WAV 16 bits mono a 44,1 kHz; OGG Vorbis para la
música) y muestra una tabla con duración, pico, sonoridad y silencio inicial
para comprobar que todos quedan al mismo volumen.

Requisitos: Python 3.8+, numpy y ffmpeg (solo para los .ogg).
"""
import argparse
import os
import subprocess
import sys
import tempfile
import wave

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import synth  # noqa: E402
from synth import SR, db  # noqa: E402
import s_ui, s_weapons, s_explosions, s_player, s_game, s_music, s_inventory, s_events  # noqa: E402,F401

SILENCE_DB = -50.0   # por debajo de esto se considera silencio al recortar
TAIL_DB = -60.0      # la cola se corta cuando queda 60 dB por debajo del pico
FADE_OUT = 0.005     # fundido final (s) para evitar el clic al cortar


def trim_start(x):
    """Quita el silencio inicial: el efecto debe sonar en cuanto se reproduce."""
    above = np.nonzero(np.abs(x) > 10 ** (SILENCE_DB / 20))[0]
    return x[above[0]:] if len(above) else x


def loudness(x, loop=False):
    """Sonoridad en dBFS RMS. Efectos: la de su ventana más fuerte (WINDOW s), que
    sirve para sonidos cortos y largos. Bucles (música, motores...): la media de
    todo el bucle, porque suenan de continuo."""
    if loop:
        return db(np.sqrt(np.mean(x ** 2)))
    w = max(1, int(synth.WINDOW * SR))
    if len(x) <= w:
        return db(np.sqrt(np.mean(x ** 2)))
    c = np.concatenate([[0.0], np.cumsum(x ** 2)])
    return db(np.sqrt((c[w:] - c[:-w]).max() / w))


def trim_end(x, level_db):
    """Quita el final cuando ya no se oye (la reverberación deja colas larguísimas)."""
    above = np.nonzero(np.abs(x) > 10 ** (level_db / 20))[0]
    return x[:above[-1] + 1] if len(above) else x


def finish(s, x):
    # quita la continua y los infrasonidos (no se oyen y gastan pico). En un bucle
    # se filtra dos vueltas seguidas y se queda la segunda, para que el filtro
    # llegue 'caliente' al principio y no haya salto al empalmar.
    if s.loop:
        x = synth.highpass(np.concatenate([x, x]), 20)[len(x):]
    else:
        x = synth.highpass(x, 20)
    if not s.loop:
        x = trim_start(x)
        x = trim_end(x, db(np.abs(x).max()) + TAIL_DB)
        k = min(int(FADE_OUT * SR), len(x))
        x[len(x) - k:] *= np.linspace(1.0, 0.0, k)
    x = x * 10 ** ((s.level - loudness(x, s.loop)) / 20)
    peak = np.abs(x).max()
    ceiling = 10 ** (synth.PEAK_DB / 20)
    if peak > ceiling:  # el nivel pedido saturaría: se baja hasta el techo
        x *= ceiling / peak
    if not s.loop:  # al bajar el volumen, el arranque puede quedar por debajo del umbral
        x = trim_start(x)
    return x


def write_wav(path, x):
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(pcm.tobytes())


def write_ogg(path, x):
    fd, tmp = tempfile.mkstemp(suffix=".wav")
    os.close(fd)
    try:
        write_wav(tmp, x)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", tmp,
                        "-c:a", "libvorbis", "-q:a", "5",
                        # número de serie fijo y sin metadatos variables: generar dos
                        # veces da el mismo fichero (git no lo ve como cambiado)
                        "-fflags", "+bitexact", "-flags:a", "+bitexact", "-serial_offset", "1",
                        path], check=True)
    finally:
        os.remove(tmp)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default=os.path.normpath(os.path.join(HERE, "..", "..")))
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    out_dir = os.path.join(args.root, "assets", "sounds")
    print(f"{'sonido':40} {'dur(s)':>7} {'pico':>7} {'nivel':>7} {'inicio':>7}")
    count = 0
    for s in synth.REGISTRY:
        if args.only and args.only not in s.path:
            continue
        x = finish(s, s.render())
        lead = (len(x) - len(trim_start(x))) / SR * 1000  # silencio inicial que queda
        path = os.path.join(out_dir, s.path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        (write_ogg if path.endswith(".ogg") else write_wav)(path, x)
        extra = ""
        if s.loop:  # salto al empalmar el final con el principio, comparado con
            # el salto típico entre dos muestras seguidas
            seam = abs(x[0] - x[-1]) / max(np.abs(np.diff(x)).mean(), 1e-12)
            extra = f"  bucle (salto {seam:.1f}x)"
        print(f"{s.path:40} {len(x) / SR:7.2f} {db(np.abs(x).max()):7.1f} "
              f"{loudness(x, s.loop):7.1f} {lead:5.0f}ms{extra}")
        count += 1
    print(f"{count} sonidos generados en {os.path.relpath(out_dir, args.root)}")


if __name__ == "__main__":
    main()
