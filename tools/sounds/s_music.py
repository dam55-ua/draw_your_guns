"""Música (assets/sounds/music/). Composiciones originales: la del menú de
estilo western y el resto de estilo bélico; se generan nota a nota con los
instrumentos de instruments.py.

Las piezas en bucle son exactas: Song.render() pliega la cola del final sobre
el principio, así que al volver a empezar no hay corte ni clic. Las de fin de
partida (victory, draw) suenan una vez: render(loop=False).
"""
from synth import sound, mix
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


# --------------------------------------------------------------------------
# Acordes extra para las variantes (mismo instrumental que la marcha)
# --------------------------------------------------------------------------

WAR_ROOT.update({"Eb": "Eb2", "D": "D2", "G": "G1", "Asus": "A1"})
WAR_PAD.update({"Eb": ["Eb3", "G3", "Bb3"], "D": ["F#3", "A3", "D4"],
                "G": ["G3", "B3", "D4"], "Asus": ["D3", "E3", "A3"]})


def pad_bar(song, chord, bar, beats=4, gain=0.07):
    song.add(pad([note(x) for x in WAR_PAD[chord]], beats * song.beat + 0.3), bar, 0, gain)


# --------------------------------------------------------------------------
# Tensión: evento activo o un jugador por equipo. 120 BPM, Re menor con el
# Mib frigio (semitono por encima de la tónica: suena a peligro), 32 compases
# (64 s) en cuatro secciones que van sumando capas.
# --------------------------------------------------------------------------

PROG_TENSION = ["Dm", "Eb", "Dm", "A", "Dm", "Eb", "Gm", "A"]
OST16 = [1.0, 0.45, 0.6, 0.45, 0.9, 0.45, 0.6, 0.45] * 2
TENSION_TUNE = [
    (0, 0, 1, "D5"), (0, 1, 1, "Eb5"), (0, 2, 2, "D5"),
    (1, 0, 1.5, "G5"), (1, 1.5, 0.5, "F5"), (1, 2, 2, "Eb5"),
    (2, 0, 1, "F5"), (2, 1, 1, "D5"), (2, 2, 2, "A4"),
    (3, 0, 2, "C#5"), (3, 2, 2, "E5"),
    (4, 0, 1, "D5"), (4, 1, 1, "F5"), (4, 2, 2, "A5"),
    (5, 0, 1, "Bb5"), (5, 1, 1, "G5"), (5, 2, 2, "Eb5"),
    (6, 0, 1, "D5"), (6, 1, 1, "G5"), (6, 2, 1, "Bb5"), (6, 3, 1, "A5"),
    (7, 0, 2, "A5"), (7, 2, 1, "E5"), (7, 3, 1, "C#5"),
]


@sound("music/gameplay_tension.ogg", level=-22, loop=True)
def gameplay_tension(rng):
    song = Song(bpm=120, bars=32, reverb=0.3)
    b = song.beat
    for bar in range(32):
        sec = bar // 8
        chord = PROG_TENSION[bar % 8]
        root = note(WAR_ROOT[chord])
        for k, acc in enumerate(OST16):  # semicorcheas de cuerdas graves
            song.add(strings_stacc(root, 0.22 * b, rng), bar, k / 4, 0.2 * acc)
            if sec >= 2:  # en la segunda mitad se dobla a la octava
                song.add(strings_stacc(root * 2, 0.22 * b, rng), bar, k / 4, 0.12 * acc)
        pad_bar(song, chord, bar, gain=0.06)
        for beat in range(4):  # bombo en cada tiempo: marcha que no para
            song.add(bass_drum(rng, 0.4), bar, beat, 0.4 if beat % 2 == 0 else 0.3)
        snare_hits = [(1, 0.8), (3, 0.8)] if sec < 2 else [(x / 2, 0.45 + 0.35 * (x % 2 == 0))
                                                           for x in range(8)]
        for beat, acc in snare_hits:
            song.add(war_snare(rng), bar, beat, 0.2 * acc)
        if bar % 2 == 1:
            song.add(snare_roll(rng, 0.5 * b), bar, 3.5, 0.18)
        if sec >= 1:  # golpes de metales sobre el acorde
            for beat in (0, 2.5):
                stab = mix(*[brass(note(x), 0.35 * b, rng) for x in WAR_PAD[chord]])
                song.add(stab, bar, beat, 0.12)
        if sec >= 2:
            for beat in range(4):
                song.add(timpani(root * 2, rng, 0.6), bar, beat, 0.12)
    for bar in (0, 8, 16, 24):
        song.add(crash(rng), bar, 0, 0.1)
    melody(song, rng, brass, 24, TENSION_TUNE, 0.28)
    return song.render(rng)


# --------------------------------------------------------------------------
# Pausa: la marcha en calma. 72 BPM, 16 compases (53 s): colchón de cuerdas,
# cuerdas punteadas (pizzicato) y, en la segunda vuelta, el tema de la marcha
# tocado suave como un arpa.
# --------------------------------------------------------------------------

PROG_PAUSE = ["Dm", "Bb", "Gm", "A", "Dm", "Bb", "Gm", "A"]


@sound("music/pause.ogg", level=-27, loop=True)
def pause(rng):
    song = Song(bpm=72, bars=16, reverb=0.45)
    for bar in range(16):
        chord = PROG_PAUSE[bar % 8]
        root = note(WAR_ROOT[chord])
        pad_bar(song, chord, bar, gain=0.1)
        for beat, mult in enumerate([2, 3, 4, 3]):  # tónica, quinta, octava, quinta
            song.add(pluck(root * mult, 1.4, rng, t60=1.0, bright=0.25), bar, beat, 0.22)
        song.add(snare(rng, 0.3, 0.1), bar, 2, 0.04)  # escobilla muy suave
    melody(song, rng, lambda f, d, r: pluck(f, d + 0.8, r, t60=2.0, bright=0.4),
           8, WAR_TUNE, 0.2)
    return song.render(rng)


# --------------------------------------------------------------------------
# Fin de partida (suenan una vez, sin bucle)
# --------------------------------------------------------------------------

VICTORY_TUNE = [
    (0, 0, 0.5, "D5"), (0, 0.5, 0.5, "D5"), (0, 1, 0.5, "D5"), (0, 1.5, 0.5, "F#5"),
    (0, 2, 2, "A5"),
    (1, 0, 1, "B5"), (1, 1, 1, "A5"), (1, 2, 1, "G5"), (1, 3, 1, "B5"),
    (2, 0, 1.5, "A5"), (2, 1.5, 0.5, "G5"), (2, 2, 1, "F#5"), (2, 3, 1, "E5"),
    (3, 0, 0.5, "D5"), (3, 0.5, 0.5, "F#5"), (3, 1, 1, "A5"), (3, 2, 2, "D6"),
]


@sound("music/victory.ogg", level=-15)
def victory(rng):
    # gana un equipo (~12 s): marcha triunfal en Re mayor y acorde final largo
    song = Song(bpm=110, bars=5, reverb=0.35, tail=3.0)
    for bar, chord in enumerate(["D", "G", "A", "D"]):
        root = note(WAR_ROOT[chord])
        for k, acc in enumerate(OSTINATO):
            song.add(strings_stacc(root * 2, 0.42 * song.beat, rng), bar, k / 2, 0.16 * acc)
        pad_bar(song, chord, bar)
        for beat, acc in MARCH:
            song.add(war_snare(rng), bar, beat, 0.18 * acc)
        song.add(bass_drum(rng), bar, 0, 0.5)
        song.add(timpani(root * 2, rng), bar, 0, 0.25)
    melody(song, rng, brass, 0, VICTORY_TUNE, 0.3)
    final = mix(*[brass(note(x), 4 * song.beat, rng) for x in ("D4", "F#4", "A4", "D5")])
    song.add(final, 4, 0, 0.22)
    song.add(snare_roll(rng, 3 * song.beat, start=0.3, end=0.8), 4, 0, 0.15)
    song.add(timpani(note("D3"), rng, 2.5), 4, 0, 0.35)
    song.add(crash(rng, 3.0), 4, 0, 0.14)
    return song.render(rng, loop=False)


DRAW_TUNE = [
    (0, 0, 2, "A4"), (0, 2, 2, "F4"),
    (1, 0, 2, "F4"), (1, 2, 2, "D4"),
    (2, 0, 2, "G4"), (2, 2, 2, "Bb4"),
    (3, 0, 4, "A4"),
]


@sound("music/draw.ogg", level=-18)
def draw(rng):
    # empate (~11 s): melodía lenta que baja y acaba en un acorde suspendido
    # (La sus4) que no resuelve: nadie gana
    song = Song(bpm=90, bars=4, reverb=0.45, tail=3.0)
    for bar, chord in enumerate(["Dm", "Bb", "Gm", "Asus"]):
        root = note(WAR_ROOT[chord])
        pad_bar(song, chord, bar, gain=0.09)
        song.add(timpani(root * 2, rng, 1.2), bar, 0, 0.18)
        song.add(bass_drum(rng), bar, 0, 0.3)
    melody(song, rng, brass, 0, DRAW_TUNE, 0.25)
    song.add(snare_roll(rng, 4 * song.beat, start=0.4, end=0.1), 3, 0, 0.08)
    return song.render(rng, loop=False)
