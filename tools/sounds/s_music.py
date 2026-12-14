"""Música en bucle (assets/sounds/music/). Composiciones originales de estilo
western; se generan nota a nota con los instrumentos de instruments.py.

Cada pieza es un bucle exacto: Song.render() pliega la cola del final sobre el
principio, así que al volver a empezar no hay corte ni clic.
"""
from synth import sound
from instruments import (note, pluck, bass, whistle, snare, shaker, strings_stacc, pad,
                         brass, war_snare, snare_roll, bass_drum, timpani, crash, Song)

# Acordes: (bajo, notas de la guitarra de grave a agudo)
CHORDS = {
    "Am": ("A2", ["A2", "E3", "A3", "C4", "E4"]),
    "G": ("G2", ["G2", "D3", "G3", "B3", "D4"]),
    "F": ("F2", ["F2", "C3", "F3", "A3", "C4"]),
    "E": ("E2", ["E2", "B2", "E3", "G#3", "B3"]),
}


def melody(song, rng, inst, bar0, notes, gain=1.0):
    """notes: [(compás relativo, tiempo, duración en tiempos, nota), ...]"""
    for bar, beat, dur, name in notes:
        song.add(inst(note(name), dur * song.beat, rng), bar0 + bar, beat, gain)


# --------------------------------------------------------------------------
# Menú: tranquila, al atardecer. 80 BPM, La menor, 16 compases (48 s).
# Guitarra arpegiada en tresillos (aire de vals perezoso), bajo, escobillas y,
# en la segunda vuelta, un silbido con la melodía.
# --------------------------------------------------------------------------

MENU_PROG = ["Am", "G", "F", "E", "Am", "G", "F", "E"]
MENU_ARP = [0, 2, 3, 4, 3, 2, 1, 2, 3, 4, 3, 2]  # 12 tresillos por compás
MENU_TUNE = [
    (0, 0, 1.5, "E5"), (0, 1.5, 0.5, "D5"), (0, 2, 1, "C5"), (0, 3, 1, "B4"),
    (1, 0, 1, "A4"), (1, 1, 1, "B4"), (1, 2, 2, "D5"),
    (2, 0, 1.5, "C5"), (2, 1.5, 0.5, "A4"), (2, 2, 1, "F4"), (2, 3, 1, "A4"),
    (3, 0, 2, "G#4"), (3, 2, 1, "B4"), (3, 3, 1, "E5"),
    (4, 0, 2, "A5"), (4, 2, 1, "G5"), (4, 3, 1, "E5"),
    (5, 0, 1.5, "D5"), (5, 1.5, 0.5, "E5"), (5, 2, 1, "D5"), (5, 3, 1, "B4"),
    (6, 0, 1, "C5"), (6, 1, 1, "A4"), (6, 2, 1, "B4"), (6, 3, 1, "G#4"),
    (7, 0, 3, "A4"),
]


@sound("music/menu.ogg", level=-22, loop=True)
def menu(rng):
    song = Song(bpm=80, bars=16, reverb=0.3)
    for bar in range(16):
        root, tones = CHORDS[MENU_PROG[bar % 8]]
        for k, idx in enumerate(MENU_ARP):
            beat = k / 3
            accent = 1.0 if k % 3 == 0 else 0.7
            song.add(pluck(note(tones[idx]), 1.2, rng, t60=1.4, bright=0.45), bar, beat,
                     0.35 * accent)
        song.add(bass(note(root), 1.6 * song.beat, rng), bar, 0, 0.6)
        song.add(bass(note(root) * 1.5, 1.6 * song.beat, rng), bar, 2, 0.45)  # quinta
        for beat in (1, 3):
            song.add(snare(rng, 0.25, 0.07), bar, beat, 0.12)
        for k in range(12):
            song.add(shaker(rng), bar, k / 3, 0.03 if k % 3 else 0.05)
    melody(song, rng, whistle, 8, MENU_TUNE, 0.25)
    return song.render(rng)


# --------------------------------------------------------------------------
# Partida: marcha de guerra. 100 BPM, Re menor, 48 compases (115,2 s).
# Una partida dura minutos, así que el bucle es largo y tiene seis secciones de
# 8 compases para que no se note la repetición:
#
#   A  0-7   entrada: ostinato de cuerdas, caja, bombo y timbales, sin tema
#   B  8-15  tema principal en los metales (entra con platillo)
#   C 16-23  respiro tenso: sin ostinato, llamadas de trompa sueltas; el ostinato
#            vuelve a mitad y un redoble largo lleva a la siguiente sección
#   D 24-31  segundo tema, con otra progresión
#   E 32-39  clímax: tema principal doblado a la octava, timbal en cada compás
#   F 40-47  salida: como la entrada; acaba en La, que lleva de nuevo a Rem
#
# Instrumentos: ostinato de cuerdas graves en staccato, caja militar con
# redobles, bombo, timbales, colchón de cuerdas y metales.
# --------------------------------------------------------------------------

WAR_ROOT = {"Dm": "D2", "Bb": "Bb1", "C": "C2", "Gm": "G1", "A": "A1"}
WAR_PAD = {"Dm": ["D3", "F3", "A3"], "Bb": ["D3", "F3", "Bb3"], "C": ["E3", "G3", "C4"],
           "Gm": ["D3", "G3", "Bb3"], "A": ["E3", "A3", "C#4"]}
PROG_MAIN = ["Dm", "Dm", "Bb", "C", "Dm", "Dm", "Gm", "A"]
PROG_TENSE = ["Gm", "Gm", "Dm", "Dm", "Bb", "Bb", "A", "A"]
PROG_SECOND = ["Bb", "C", "Dm", "Dm", "Gm", "Gm", "A", "A"]
# corcheas del ostinato: acento (1 = fuerte) en 1, 2-y y 4
OSTINATO = [1.0, 0.55, 0.6, 0.9, 0.6, 0.55, 0.9, 0.6]
# caja: (tiempo, intensidad) por compás, ritmo de marcha
MARCH = [(0, 1.0), (1, 0.6), (1.75, 0.45), (2, 0.8), (3, 0.6), (3.5, 0.7)]
MARCH_SOFT = [(0, 0.7), (2, 0.5), (3.5, 0.4)]

WAR_TUNE = [
    (0, 0, 1.5, "D4"), (0, 1.5, 0.5, "A4"), (0, 2, 2, "A4"),
    (1, 0, 0.5, "G4"), (1, 0.5, 0.5, "F4"), (1, 1, 1, "E4"), (1, 2, 1, "F4"), (1, 3, 1, "D4"),
    (2, 0, 1.5, "F4"), (2, 1.5, 0.5, "Bb4"), (2, 2, 2, "D5"),
    (3, 0, 1.5, "C5"), (3, 1.5, 0.5, "Bb4"), (3, 2, 2, "G4"),
    (4, 0, 1.5, "A4"), (4, 1.5, 0.5, "D5"), (4, 2, 2, "D5"),
    (5, 0, 0.5, "E5"), (5, 0.5, 0.5, "D5"), (5, 1, 1, "C5"), (5, 2, 2, "A4"),
    (6, 0, 1, "Bb4"), (6, 1, 1, "G4"), (6, 2, 1.5, "D5"), (6, 3.5, 0.5, "C5"),
    (7, 0, 2, "A4"), (7, 2, 1, "C#5"), (7, 3, 1, "E5"),
]
HORN_CALLS = [  # sección C: llamadas sueltas, con silencios
    (0, 0, 1, "G4"), (0, 1, 3, "D5"),
    (2, 0, 1, "F4"), (2, 1, 3, "A4"),
    (4, 0, 1, "F4"), (4, 1, 2, "D5"), (4, 3, 1, "C5"), (5, 0, 3, "Bb4"),
    (6, 0, 1, "A4"), (6, 1, 3, "E5"),
]
SECOND_TUNE = [
    (0, 0, 1, "D5"), (0, 1, 1, "F5"), (0, 2, 1, "D5"), (0, 3, 1, "Bb4"),
    (1, 0, 1, "C5"), (1, 1, 1, "E5"), (1, 2, 2, "G5"),
    (2, 0, 1.5, "F5"), (2, 1.5, 0.5, "E5"), (2, 2, 1, "D5"), (2, 3, 1, "A4"),
    (3, 0, 3, "D5"),
    (4, 0, 1, "Bb4"), (4, 1, 1, "D5"), (4, 2, 1.5, "G5"), (4, 3.5, 0.5, "F5"),
    (5, 0, 1, "D5"), (5, 1, 1, "C5"), (5, 2, 2, "Bb4"),
    (6, 0, 1, "A4"), (6, 1, 1, "C#5"), (6, 2, 1, "E5"), (6, 3, 1, "G5"),
    (7, 0, 2, "A5"), (7, 2, 2, "E5"),
]


def octave_down(notes):
    return [(bar, beat, dur, name[:-1] + str(int(name[-1]) - 1))
            for bar, beat, dur, name in notes]


def war_bar(song, rng, bar, chord, ostinato=1.0, snare=MARCH, snare_gain=1.0,
            roll=False, kick=True, timp=False):
    """Un compás de acompañamiento."""
    b = song.beat
    root = note(WAR_ROOT[chord])
    if ostinato:
        for k, acc in enumerate(OSTINATO):  # cuerdas graves en octavas
            song.add(strings_stacc(root, 0.42 * b, rng), bar, k / 2, 0.22 * acc * ostinato)
            song.add(strings_stacc(root * 2, 0.42 * b, rng), bar, k / 2, 0.14 * acc * ostinato)
    song.add(pad([note(x) for x in WAR_PAD[chord]], 4 * b + 0.3), bar, 0, 0.07)
    for beat, acc in snare:
        song.add(war_snare(rng), bar, beat, 0.2 * acc * snare_gain)
    if roll:  # redoble que lleva al compás siguiente
        song.add(snare_roll(rng, 0.5 * b), bar, 3.5, 0.18 * snare_gain)
    if kick:
        song.add(bass_drum(rng), bar, 0, 0.55)
        song.add(bass_drum(rng), bar, 2, 0.45)
    if timp:  # timbal: tónica y quinta
        song.add(timpani(root * 2, rng), bar, 0, 0.25)
        song.add(timpani(root * 3, rng, 0.8), bar, 2.5, 0.14)


@sound("music/gameplay.ogg", level=-23, loop=True)
def gameplay(rng):
    song = Song(bpm=100, bars=48, reverb=0.35)
    b = song.beat
    for k in range(8):
        odd = k % 2 == 1
        # A: entrada
        war_bar(song, rng, k, PROG_MAIN[k], ostinato=0.85, roll=odd, timp=not odd)
        # B: tema principal
        war_bar(song, rng, 8 + k, PROG_MAIN[k], roll=odd, timp=not odd)
        # C: respiro tenso; el ostinato vuelve en la segunda mitad, creciendo
        war_bar(song, rng, 16 + k, PROG_TENSE[k],
                ostinato=0.0 if k < 4 else 0.5 + 0.15 * (k - 4),
                snare=MARCH_SOFT if k < 6 else MARCH, snare_gain=0.8,
                kick=k % 2 == 0 or k >= 4, timp=True)
        # D: segundo tema
        war_bar(song, rng, 24 + k, PROG_SECOND[k], roll=odd, timp=not odd)
        # E: clímax
        war_bar(song, rng, 32 + k, PROG_MAIN[k], ostinato=1.1, roll=odd, timp=True)
        # F: salida, como la entrada
        war_bar(song, rng, 40 + k, PROG_MAIN[k], ostinato=0.85, roll=odd and k < 6,
                timp=not odd)
    # redoble largo al final de C y de F (lleva a D y de vuelta a A)
    song.add(snare_roll(rng, 4 * b, start=0.15, end=1.0), 23, 0, 0.2)
    song.add(snare_roll(rng, 2 * b, start=0.15, end=0.8), 47, 2, 0.18)
    for bar, g in [(0, 0.08), (8, 0.12), (24, 0.1), (32, 0.14)]:
        song.add(crash(rng), bar, 0, g)
    melody(song, rng, brass, 8, WAR_TUNE, 0.3)
    melody(song, rng, brass, 16, HORN_CALLS, 0.24)
    melody(song, rng, brass, 24, SECOND_TUNE, 0.27)
    melody(song, rng, brass, 32, WAR_TUNE, 0.3)
    melody(song, rng, brass, 32, octave_down(WAR_TUNE), 0.22)
    return song.render(rng)
