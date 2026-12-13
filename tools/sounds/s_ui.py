"""Sonidos de interfaz y menús (assets/sounds/ui/)."""
from synth import sound, osc, env_exp, ramp, mix, at, echo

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
