"""
Sintetizador mínimo para los sonidos del juego (solo numpy).

Cada sonido es una función que recibe un generador aleatorio (con semilla fija,
para que generar dos veces dé el mismo resultado) y devuelve una señal mono en
float, en el rango aproximado [-1, 1]. Se registra con el decorador @sound:

    @sound("ui/hover.wav", level=-24)
    def hover(rng):
        return osc(1400, 0.05) * env_exp(0.05, 0.012)

build.py recorta el silencio inicial, normaliza el volumen al nivel indicado,
añade un fundido de salida corto y escribe el WAV (o el OGG para la música).
"""
import math
import zlib

import numpy as np

SR = 44100          # frecuencia de muestreo (Hz)
PEAK_DB = -1.0      # techo de pico tras normalizar (dBFS)
WINDOW = 0.05       # ventana (s) para medir la sonoridad de un sonido

REGISTRY = []


class Sound:
    def __init__(self, path, fn, level, loop):
        self.path = path      # ruta relativa a assets/sounds/
        self.fn = fn
        self.level = level    # sonoridad objetivo (dBFS RMS en la ventana más fuerte)
        self.loop = loop      # True: bucle; no se recorta ni se le hacen fundidos

    def render(self):
        rng = np.random.default_rng(zlib.crc32(self.path.encode()))
        return np.asarray(self.fn(rng), dtype=np.float64)


def sound(path, level=-16.0, loop=False):
    """Registra un sonido. level: sonoridad objetivo en dBFS (más negativo = más bajo)."""
    def deco(fn):
        REGISTRY.append(Sound(path, fn, level, loop))
        return fn
    return deco


# --------------------------------------------------------------------------
# Tiempo y envolventes
# --------------------------------------------------------------------------

def n(dur):
    """Número de muestras de una duración en segundos."""
    return int(round(dur * SR))


def t(dur):
    """Eje de tiempos (s) de una duración."""
    return np.arange(n(dur)) / SR


def env_exp(dur, tau, attack=0.002):
    """Ataque lineal corto y caída exponencial (tau = tiempo hasta 1/e)."""
    x = t(dur)
    e = np.exp(-x / tau)
    a = n(attack)
    if a > 0:
        e[:a] *= np.linspace(0.0, 1.0, a, endpoint=False)
    return e


def env(points, dur=None):
    """Envolvente lineal a tramos: points = [(tiempo, valor), ...]."""
    ts, vs = zip(*points)
    return np.interp(t(dur if dur is not None else ts[-1]), ts, vs)


def ramp(a, b, dur, curve="exp"):
    """Valores de a a b (p. ej. una frecuencia que sube o baja)."""
    x = np.linspace(0.0, 1.0, n(dur), endpoint=False)
    if curve == "exp" and a > 0 and b > 0:
        return a * (b / a) ** x
    return a + (b - a) * x


# --------------------------------------------------------------------------
# Generadores
# --------------------------------------------------------------------------

def osc(freq, dur, shape="sine", phase=0.0):
    """Oscilador. freq puede ser un número o un array (glissando) de n(dur) valores."""
    f = np.broadcast_to(np.asarray(freq, dtype=np.float64), (n(dur),))
    ph = phase + 2 * math.pi * np.cumsum(f) / SR
    if shape == "sine":
        return np.sin(ph)
    p = (ph / (2 * math.pi)) % 1.0
    if shape == "tri":
        return 4 * np.abs(p - 0.5) - 1
    if shape == "saw":
        return 2 * p - 1
    if shape == "square":
        return np.where(p < 0.5, 1.0, -1.0)
    raise ValueError(shape)


def noise(dur, rng):
    """Ruido blanco."""
    return rng.uniform(-1.0, 1.0, n(dur))


# --------------------------------------------------------------------------
# Filtros
# --------------------------------------------------------------------------

def band(x, lo=0.0, hi=None, slope=0.15):
    """Filtro por FFT que deja pasar [lo, hi] Hz con flancos suaves (fase cero).

    slope: anchura de los flancos en octavas relativas (0.15 ~ suave).
    """
    # se rellena con ceros para que la FFT no 'dé la vuelta' (el final del sonido
    # no debe reaparecer al principio)
    size = 1 << (2 * len(x) - 1).bit_length()
    spec = np.fft.rfft(x, size)
    f = np.fft.rfftfreq(size, 1.0 / SR)
    g = np.ones_like(f)
    if lo > 0:
        g *= 1.0 / (1.0 + (lo / np.maximum(f, 1e-9)) ** (2 / slope))
    if hi is not None:
        g *= 1.0 / (1.0 + (f / hi) ** (2 / slope))
    return np.fft.irfft(spec * g, size)[:len(x)]


def lowpass(x, cutoff):
    """Paso bajo de un polo. cutoff puede variar en el tiempo (array)."""
    c = np.broadcast_to(np.asarray(cutoff, dtype=np.float64), x.shape)
    a = 1.0 - np.exp(-2 * math.pi * c / SR)
    y = np.empty_like(x)
    s = 0.0
    for i, (xi, ai) in enumerate(zip(x.tolist(), a.tolist())):
        s += ai * (xi - s)
        y[i] = s
    return y


def highpass(x, cutoff):
    return x - lowpass(x, cutoff)


def resonator(x, freq, bw):
    """Paso banda resonante (biquad) centrado en freq con ancho de banda bw Hz.
    Varios en paralelo hacen de formantes de una voz."""
    w0 = 2 * math.pi * freq / SR
    alpha = math.sin(w0) * math.sinh(math.log(2) / 2 * (bw / freq) * w0 / math.sin(w0))
    a0 = 1 + alpha
    b0, b2 = alpha / a0, -alpha / a0
    a1, a2 = -2 * math.cos(w0) / a0, (1 - alpha) / a0
    y = np.empty_like(x)
    x1 = x2 = y1 = y2 = 0.0
    for i, xi in enumerate(x.tolist()):
        yi = b0 * xi + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, xi, y1, yi
        y[i] = yi
    return y


# Formantes (F1, F2, F3 en Hz) de algunas vocales de una voz adulta
VOWELS = {"a": (730, 1090, 2440), "o": (500, 900, 2500), "u": (320, 870, 2240),
          "e": (530, 1840, 2480)}


def voice(pitch, dur, vowel, rng, breath=0.15, rough=0.0):
    """Voz sintética: fuente glótica (diente de sierra con un poco de temblor)
    filtrada por los formantes de la vocal. pitch puede ser un array (entonación).
    rough añade aspereza (gruñido) modulando la amplitud a ritmo irregular."""
    p = np.broadcast_to(np.asarray(pitch, dtype=np.float64), (n(dur),))
    wobble = lowpass(noise(dur, rng), 30)
    jitter = 1 + 0.015 * wobble / max(abs(wobble).max(), 1e-9)
    src = lowpass(osc(p * jitter, dur, "saw"), 3000) + breath * noise(dur, rng)
    if rough:
        mod = lowpass(noise(dur, rng), 60)
        src *= 1 + rough * mod / max(abs(mod).max(), 1e-9)
    f1, f2, f3 = VOWELS[vowel]
    return mix(resonator(src, f1, 90), 0.6 * resonator(src, f2, 110),
               0.25 * resonator(src, f3, 150))


# --------------------------------------------------------------------------
# Montaje
# --------------------------------------------------------------------------

def at(x, start):
    """Desplaza una señal start segundos (rellena con silencio delante)."""
    return np.concatenate([np.zeros(n(start)), x])


def mix(*signals):
    """Suma señales de distinta longitud."""
    out = np.zeros(max(len(s) for s in signals))
    for s in signals:
        out[:len(s)] += s
    return out


def seq(*signals):
    """Concatena señales una detrás de otra."""
    return np.concatenate(signals)


def fade_out(x, dur):
    """Fundido lineal en los últimos dur segundos."""
    x = x.copy()
    k = min(n(dur), len(x))
    x[len(x) - k:] *= np.linspace(1.0, 0.0, k)
    return x


def loop_crossfade(x, length, fade=0.15):
    """Convierte un sonido continuo (ruido de motor, mecha...) en un bucle sin
    corte: x debe durar al menos length + fade segundos. Lo que pasa del final se
    funde (a potencia constante) con el principio, así el último instante enlaza
    con el primero."""
    L, F = n(length), n(fade)
    assert len(x) >= L + F
    out = x[:L].copy()
    k = np.linspace(0.0, 1.0, F)
    out[:F] = x[:F] * np.sin(k * math.pi / 2) + x[L:L + F] * np.cos(k * math.pi / 2)
    return out


def echo(x, delay, feedback=0.35, taps=3):
    """Ecos simples (repeticiones atenuadas)."""
    return mix(x, *[at(x * feedback ** k, delay * k) for k in range(1, taps + 1)])


def saturate(x, drive=2.0):
    """Saturación suave (da cuerpo a disparos y explosiones)."""
    return np.tanh(drive * x) / np.tanh(drive)


def clip(x, drive=4.0):
    """Saturación fuerte: imita la grabación real de un disparo, que siempre satura
    el micrófono, y reduce el factor de cresta (suena más fuerte a igual pico)."""
    return np.tanh(drive * x) / np.tanh(drive)


# --------------------------------------------------------------------------
# Física del disparo y de la explosión
# --------------------------------------------------------------------------

def friedlander(T, b=1.5, dur=None):
    """Onda de choque de Friedlander: p(t) = (1 - t/T) * exp(-b t / T).

    Es la forma de la presión de una detonación (fogonazo del cañón, explosión):
    un salto positivo instantáneo y una fase negativa más larga (forma de 'N').
    T es la duración de la fase positiva: ~1 ms en un arma, decenas de ms en
    una explosión. Es lo que hace que no suene a tambor, sino a chasquido/golpe
    de aire sin tono.
    """
    x = t(dur if dur is not None else 8 * T)
    return (1 - x / T) * np.exp(-b * x / T)


def modal(freqs, taus, amps, dur):
    """Síntesis modal: suma de parciales inarmónicos con caídas distintas.
    Sirve para piezas metálicas (corredera, anilla, casquillo)."""
    out = np.zeros(n(dur))
    for f, tau, a in zip(freqs, taus, amps):
        out += a * osc(f, dur) * env_exp(dur, tau, attack=0.0002)
    return out


def grains(rng, dur, count, start, end, gdur, lo, hi, tau, curve=2.0, amp=(0.3, 1.0)):
    """Granos cortos de ruido repartidos en [start, end] s, más densos al principio
    (curve > 1). Sirve para chisporroteo, metralla y escombros que caen."""
    out = np.zeros(n(dur))
    src = band(noise(dur, rng), lo=lo, hi=hi)
    g = n(gdur)
    e = env_exp(gdur, tau, attack=0.0003)
    for _ in range(count):
        pos = n(start + (end - start) * rng.random() ** curve)
        if pos + g > len(out):
            continue
        k = rng.integers(0, len(src) - g)
        out[pos:pos + g] += rng.uniform(*amp) * src[k:k + g] * e
    return out


# --------------------------------------------------------------------------
# Espacio: reverberación por convolución
# --------------------------------------------------------------------------

def room_ir(rng, dur, tau, bright=8000, dark=700, predelay=0.008):
    """Respuesta al impulso sintética: ruido con caída exponencial cuyo filtro se
    va cerrando (los agudos se apagan antes que los graves, como en un espacio real)."""
    ir = lowpass(noise(dur, rng), ramp(bright, dark, dur)) * env_exp(dur, tau, attack=0.004)
    ir = np.concatenate([np.zeros(n(predelay)), ir])
    return ir / np.sqrt(np.sum(ir ** 2))


def convolve(x, ir):
    size = len(x) + len(ir) - 1
    nfft = 1 << (size - 1).bit_length()
    return np.fft.irfft(np.fft.rfft(x, nfft) * np.fft.rfft(ir, nfft), nfft)[:size]


def space(x, ir, wet=0.5, reflections=(), dry=1.0):
    """Coloca un sonido seco en un espacio.

    reflections: [(retardo s, ganancia, corte Hz), ...] ecos discretos (paredes del
    cañón, edificios), cada uno más apagado. ir: cola difusa (room_ir).
    """
    x = fade_out(x, 0.03)  # si el sonido seco acaba de golpe, cada eco haría 'clic'
    peak = np.abs(x).max()
    tail = convolve(x, ir)
    tail *= peak / max(np.abs(tail).max(), 1e-12)
    parts = [dry * x, wet * tail]
    for d, g, cut in reflections:
        parts.append(at(g * band(x, hi=cut), d))
    return mix(*parts)


def db(x):
    return 20 * math.log10(max(x, 1e-12))
