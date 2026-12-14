"""Sonidos de interfaz y menús (assets/sounds/ui/)."""
from synth import (sound, osc, noise, env, env_exp, ramp, band, lowpass, highpass, mix,
                   at, echo, modal)
from instruments import note, brass, war_snare, snare_roll, crash

# Niveles: la interfaz suena por debajo de la acción para no tapar la partida.
UI = -24.0


def chime(freq, dur=0.16, tau=0.05, bright=0.35):
    """Nota de campanilla: seno con un armónico de triángulo y caída rápida."""
    return (osc(freq, dur) + bright * osc(freq * 2, dur, "tri")) * env_exp(dur, tau)


@sound("ui/hover.wav", level=UI - 4)
def hover(rng):
    # 'tic' corto y suave con una pequeña caída de tono
    d = 0.05
    return osc(ramp(1700, 1400, d), d) * env_exp(d, 0.012, attack=0.001)


@sound("ui/confirm.wav", level=UI)
def confirm(rng):
    # dos notas que suben (Mi6 -> Si6): sensación de "aceptado"
    return echo(mix(chime(1318.5), at(chime(1975.5, 0.25, 0.08), 0.07)),
                delay=0.09, feedback=0.25, taps=2)


@sound("ui/back.wav", level=UI - 1)
def back(rng):
    # las mismas notas al revés y más apagadas: "volver"
    return mix(chime(1975.5, bright=0.15), at(chime(1318.5, 0.22, 0.07, bright=0.15), 0.07))


def marimba(freq, dur=0.3):
    """Láminas de madera: fundamental y los parciales altos de una marimba."""
    return modal([freq, freq * 3.93, freq * 9.2], [0.09, 0.025, 0.008],
                 [1.0, 0.35, 0.12], dur)


def click(rng, freq, dur=0.03):
    """Clic de interruptor: golpecito de ruido y una resonancia corta de plástico."""
    tick = band(noise(0.004, rng), lo=2500) * env_exp(0.004, 0.0006, attack=0.0001)
    body = modal([freq, freq * 2.7], [0.006, 0.003], [1.0, 0.4], dur)
    return mix(0.7 * tick, body)


@sound("ui/open_menu.wav", level=UI)
def open_menu(rng):
    # el panel 'sube': soplo de ruido que se abre y una nota al final
    d = 0.16
    swoosh = highpass(lowpass(noise(d, rng), ramp(800, 6000, d)), 400)
    swoosh *= env([(0, 0.25), (0.1, 1.0), (d, 0)])  # sin silencio al principio
    return mix(0.5 * swoosh, at(chime(1760, 0.25, 0.07, bright=0.25), 0.1))


@sound("ui/toggle.wav", level=UI - 2)
def toggle(rng):
    # interruptor: 'clic' al bajar y 'clac' más agudo al encajar
    return mix(click(rng, 1900), at(0.8 * click(rng, 2600), 0.035))


@sound("ui/value_tick.wav", level=UI - 5)
def value_tick(rng):
    # muesca de una rueda dentada: muy corto, para poder repetirse rápido
    return click(rng, 2300, 0.025)


@sound("ui/accessory_select.wav", level=UI)
def accessory_select(rng):
    # 'pop' alegre (burbuja que sube) y dos destellos agudos
    d = 0.07
    pop = osc(ramp(380, 950, d), d) * env_exp(d, 0.025, attack=0.001)
    return mix(pop, at(0.6 * chime(2349.3, 0.2, 0.05), 0.05),
               at(0.5 * chime(3136.0, 0.25, 0.06), 0.1))


@sound("ui/confirm_dialog.wav", level=UI)
def confirm_dialog(rng):
    # '¿seguro?': dos notas de marimba que suben y se quedan en el aire
    return mix(marimba(note("A5")), at(marimba(note("D6"), 0.45), 0.12))


@sound("ui/start_match.wav", level=-16)
def start_match(rng):
    # empieza la partida: redoble corto y llamada de metales con platillo,
    # a juego con la marcha de la música de partida
    roll = snare_roll(rng, 0.4, rate=28, start=0.3, end=1.0)
    call = mix(brass(note("D4"), 0.12, rng), at(brass(note("A4"), 0.12, rng), 0.14),
               at(brass(note("D5"), 0.7, rng), 0.28),
               at(0.6 * brass(note("A4"), 0.7, rng), 0.28))
    hit = mix(war_snare(rng), 0.5 * crash(rng, 1.5))
    return mix(0.5 * roll, at(call, 0.4), at(0.6 * hit, 0.68))
