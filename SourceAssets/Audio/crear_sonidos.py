"""Crea todos los sonidos y la música de Cheesy Does It desde cero (síntesis; sin muestras de terceros).
Uso: python3 crear_sonidos.py carpeta_salida"""
import sys, os, wave
import numpy as np
from scipy.signal import butter, sosfilt, fftconvolve, lfilter
SR = 48000; rng = np.random.default_rng(7); OUT = sys.argv[1]; os.makedirs(OUT, exist_ok=True)
T = lambda d: np.arange(int(d * SR)) / SR
def filt(x, kind, f, order=2): return sosfilt(butter(order, f, kind, fs=SR, output='sos'), x, axis=0)
def noise(d): return rng.standard_normal(int(d * SR))
def env(d, a=.004, tau=.1): t = T(d); return np.minimum(1, t / a) * np.exp(-t / tau)
def sweep(f): return np.sin(2 * np.pi * np.cumsum(f) / SR)          # f: Hz por muestra
def mix(d, *parts):
    y = np.zeros(int(d * SR))
    for at, x in parts:
        i = int(at * SR); n = min(len(x), len(y) - i); y[i:i + n] += x[:n]
    return y
def fade(x, a=.002, b=.02):
    x = x.copy(); n = int(a * SR); m = int(b * SR); x[:n] *= np.linspace(0, 1, n); x[-m:] *= np.linspace(1, 0, m); return x
def room(x, d=.35, wet=.12):                                         # sala corta
    ir = filt(noise(d), 'lowpass', 5000) * np.exp(-T(d) / (d / 5)); ir /= np.sqrt((ir ** 2).sum())
    return np.concatenate([x, np.zeros(int(d * SR))]) + wet * np.concatenate([fftconvolve(x, ir), [0]])[:len(x) + int(d * SR)]
def save(name, x, peak=.8, loop=False):
    x = np.asarray(x, float); x = x - x.mean(axis=0)
    if not loop: x = fade(x) if x.ndim == 1 else x
    x = x / np.abs(x).max() * peak; q = (x * 32767).round().astype('<i2')
    with wave.open(f'{OUT}/{name}.wav', 'wb') as w:
        w.setnchannels(1 if x.ndim == 1 else x.shape[1]); w.setsampwidth(2); w.setframerate(SR); w.writeframes(q.tobytes())
def squeak(d, f0, f1, f2, amp=1, rasp=.15):                          # chillido: tono que sube y baja, con armónicos
    t = np.linspace(0, 1, int(d * SR)); f = np.where(t < .35, f0 + (f1 - f0) * np.sin(t / .35 * np.pi / 2), f1 + (f2 - f1) * (np.maximum(0, t - .35) / .65) ** 1.3)
    f = f * (1 + .02 * np.sin(2 * np.pi * 38 * t * d)); ph = 2 * np.pi * np.cumsum(f) / SR
    y = np.sin(ph) + .35 * np.sin(2 * ph) + .12 * np.sin(3 * ph) + rasp * filt(rng.standard_normal(len(t)), 'bandpass', [2500, 6000])
    return amp * y * np.sin(np.pi * np.clip(t * 1.02, 0, 1)) ** .6
def pluck(f, d, bright=.5, damp=.996):                               # Karplus-Strong afinado: cuerda pellizcada
    N = SR / f - .5; n = int(N); fr = N - n; x = np.zeros(int(d * SR)); b = filt(rng.standard_normal(n), 'lowpass', 1200 + 9000 * bright, 1); x[:n] = b - b.mean()
    a = np.zeros(n + 3); a[0] = 1; g = damp; a[n] -= g * .5 * (1 - fr); a[n + 1] -= g * .5; a[n + 2] -= g * .5 * fr
    return lfilter([1], a, x) / 3
def bell(f, d=.6, tau=.18):
    t = T(d); return (np.sin(2 * np.pi * f * t) * np.exp(-t / tau) + .4 * np.sin(2 * np.pi * f * 2.76 * t) * np.exp(-t / (tau * .4)) + .15 * np.sin(2 * np.pi * f * 5.4 * t) * np.exp(-t / (tau * .15))) * np.minimum(1, t / .002)
hz = lambda m: 440 * 2 ** ((m - 69) / 12)

# ---------- rueda de queso al rodar: bucle de 2 s sin costura, hecho en frecuencia (periódico) ----------
def ring(d, lo, hi, tilt):
    n = int(d * SR); f = np.fft.rfftfreq(n, 1 / SR); S = np.where((f > lo) & (f < hi), 1 / np.maximum(f, 1) ** tilt, 0) * np.exp(2j * np.pi * rng.random(len(f))); y = np.fft.irfft(S, n); return y / y.std()
d = 2.; t = T(d); wob = 1 + .28 * np.sin(2 * np.pi * 3 * t) + .14 * np.sin(2 * np.pi * 7 * t + 1)
grit = np.zeros(len(t))
for i in rng.integers(0, len(t), 70):
    c = env(.03, .001, .005) * filt(noise(.03), 'bandpass', [500, 2600]) * rng.uniform(.3, 1); k = (i + np.arange(len(c))) % len(t); grit[k] += c
save('S_Rodar', (ring(d, 90, 520, .7) + .3 * ring(d, 420, 1800, .8)) * wob + 1.4 * grit, .6, True)
# ---------- salto ----------
d = .87; t = T(d); u = t / d                                          # carga: dura lo mismo que la carga del juego
f = 170 * 2 ** (1.7 * u); ph = 2 * np.pi * np.cumsum(f * (1 + .012 * np.sin(2 * np.pi * (9 + 14 * u) * t))) / SR
creak = filt(np.sign(np.sin(2 * np.pi * np.cumsum(26 + 70 * u) / SR)) * noise(d), 'bandpass', [700, 2600])
save('S_Carga', ((np.sin(ph) + .4 * np.sin(2 * ph) + .2 * np.sin(3 * ph)) * (.35 + .65 * u) + .22 * creak * u) * np.minimum(1, t / .03), .5)
save('S_CargaLista', room(mix(.4, (0, bell(hz(88), .4, .1)), (.05, bell(hz(93), .35, .1))), .2), .45)
def boing(hi, d):
    t = T(d); return sweep(190 + (hi - 190) * (1 - np.exp(-t / (d * .22)))) * env(d, .003, d * .35)
save('S_Salto', room(mix(.42, (0, boing(620, .4)), (0, .5 * filt(noise(.12), 'lowpass', 1800) * env(.12, .002, .03)), (.03, squeak(.13, 1500, 2300, 1900, .28))), .25), .7)
# ---------- contacto ----------
for i in range(1, 4):
    t = T(.3); thump = sweep(88 + 130 * np.exp(-t / .03) * rng.uniform(.9, 1.1)) * env(.3, .001, .07)
    save(f'S_Aterrizaje_{i}', room(thump + .6 * filt(noise(.3), 'bandpass', [180, 1500]) * env(.3, .001, .035) + .1 * filt(noise(.3), 'bandpass', [1500, 4000]) * env(.3, .004, .05), .2, .08), .8)
    t = T(.28); f = rng.uniform(165, 200); wood = sum(a * np.sin(2 * np.pi * f * r * t) * np.exp(-t / q) for r, a, q in [(1, 1, .06), (2.4, .5, .035), (4.1, .3, .018)])
    save(f'S_Golpe_{i}', room(wood + .5 * filt(noise(.28), 'lowpass', 2500) * env(.28, .0008, .012), .25, .1), .8)
save('S_Porrazo', room(mix(.6, (0, sweep(78 + 110 * np.exp(-T(.4) / .04)) * env(.4, .001, .1)), (0, .5 * filt(noise(.4), 'bandpass', [150, 1200]) * env(.4, .001, .06)), (.17, .4 * sweep(60 + 70 * np.exp(-T(.25) / .03)) * env(.25, .001, .05)), (.29, .2 * sweep(65 + 60 * np.exp(-T(.2) / .03)) * env(.2, .001, .04))), .25), .8)
# ---------- ratón ----------
for i, (a, b, c, d) in enumerate([(1500, 2700, 1300, .26), (1700, 2500, 1500, .2), (1400, 2900, 1700, .3)], 1): save(f'S_Caida_{i}', room(mix(d + .22, (0, squeak(d, a, b, c)), (d + .02, squeak(.12, 1900, 2200, 1500, .5))), .25), .55)
for i, (a, b, c) in enumerate([(1600, 2100, 1900), (1900, 2500, 2100), (1500, 2300, 2000)], 1): save(f'S_Raton_{i}', room(squeak(.11, a, b, c), .2), .4)
d = 1.1; t = T(d); save('S_Vacio', room(sweep(1500 * np.exp(-t * 1.75) * (1 + .03 * np.sin(2 * np.pi * 7 * t))) * np.sin(np.pi * np.clip(t / d, 0, 1)) ** .5 + .12 * filt(noise(d), 'bandpass', [500, 2000]) * t, .4, .2), .5)
# ---------- premios y menú ----------
save('S_Quesito', room(mix(.6, (0, bell(hz(83))), (.07, bell(hz(88))), (.02, .3 * filt(noise(.05), 'highpass', 3000) * env(.05, .001, .008))), .3), .5)
save('S_Control', room(mix(1.1, *[(i * .09, bell(hz(m), .8, .25)) for i, m in enumerate([72, 76, 79, 84])]), .5, .2), .5)
save('S_Boton', room(mix(.12, (0, pluck(hz(79), .12, .4, .97)), (0, .3 * bell(hz(91), .1, .03))), .1, .05), .4)

# ---------- música: vals de viaje original, 3/4, 48 compases a 168 ----------
BPM = 168; Q = 60 / BPM; BARS = 48; L = int(round(BARS * 3 * Q * SR)); TAIL = 3 * SR
def reed(m, d, vib=.004):                                            # acordeón: tres lengüetas algo desafinadas
    t = T(d + .07); y = np.zeros(len(t))
    for cents, g in ((0, 1), (9, .7), (-8, .6)):
        ph = 2 * np.pi * np.cumsum(hz(m) * 2 ** (cents / 1200) * (1 + vib * np.sin(2 * np.pi * 5.3 * t) * np.clip(t * 3, 0, 1))) / SR + rng.random() * 6
        y += g * sum(np.sin(k * ph) / k ** 1.15 * (1.25 if k % 2 else .8) for k in range(1, 13) if hz(m) * k < 9000)
    return y / 3 * np.minimum(1, t / .022) * np.minimum(1, np.maximum(0, (d + .07 - t)) / .07) * (.85 + .15 * np.exp(-t / .2))
CH = {'C': (48, [60, 64, 67]), 'G7': (43, [59, 62, 65]), 'Dm': (50, [57, 62, 65]), 'E7': (52, [56, 62, 64]), 'Am': (45, [57, 60, 64]), 'D7': (50, [57, 60, 66]), 'A7': (45, [61, 64, 67]), 'F': (41, [57, 60, 65]), 'B7': (47, [57, 63, 66])}
H = 'C C G7 G7 Dm G7 C C C E7 Am Am D7 D7 G7 G7 C C G7 G7 Dm G7 C A7 Dm G7 C A7 D7 G7 C C Am Am E7 E7 E7 E7 Am Am Dm Dm Am Am B7 B7 E7 G7'.split()
# melodía propia: 'nota:tiempos', '-' silencio
MEL = '''76:1 79:.5 78:.5 79:1|84:2 79:1|77:1 74:.5 73:.5 74:1|79:2 -:1|77:.5 76:.5 74:1 81:1|79:1 77:1 74:1|76:3|-:1 72:1 74:1
76:1 79:.5 78:.5 79:1|80:2 83:1|84:1.5 83:.5 81:1|76:3|78:1 81:.5 80:.5 81:1|84:1 82:.5 81:.5 78:1|79:3|-:1 67:.5 71:.5 74:1
76:1 79:.5 78:.5 79:1|84:2 88:1|86:1 83:.5 82:.5 83:1|79:2 -:1|77:.5 79:.5 81:1 84:1|83:1 81:1 77:1|76:2 72:1|73:1 76:1 79:1
81:1.5 80:.5 81:1|77:1 74:1 71:1|72:1 76:.5 75:.5 76:1|79:2 76:1|74:1 78:1 81:1|83:.5 81:.5 79:1 77:1|72:1 -:.5 67:.5 72:1|-:3
69:1.5 71:.5 72:1|76:2 72:1|71:1.5 72:.5 74:1|80:2 -:1|83:1 80:.5 79:.5 80:1|76:1 74:1 71:1|72:1 76:1 81:1|81:3
81:1.5 82:.5 81:1|77:2 74:1|76:1.5 77:.5 76:1|72:2 69:1|75:1 78:.5 77:.5 78:1|81:1 78:1 75:1|76:1 80:1 83:1|79:.5 77:.5 74:1 71:1'''.replace('\n', '|').split('|')
assert len(MEL) == BARS == len(H)
dry = np.zeros((L + TAIL, 2)); send = np.zeros(L + TAIL)
def put(at, x, g, pan=0, rv=.3):
    i = int(max(0, at) * SR); n = min(len(x), L + TAIL - i); x = x[:n] * g; dry[i:i + n, 0] += x * np.cos((pan + 1) * np.pi / 4); dry[i:i + n, 1] += x * np.sin((pan + 1) * np.pi / 4); send[i:i + n] += x * rv
hum = lambda s=.006: rng.normal(0, s)
for b, (h, bar) in enumerate(zip(H, MEL)):
    t0 = b * 3 * Q; root, notes = CH[h]; sec = b // 16
    bass = root if b % 2 == 0 else (root + 7 if root < 47 else root - 5)
    put(t0 + hum(), filt(pluck(hz(bass), 1.0, .25, .995), 'lowpass', 1500), 1.0, 0, .1); t = T(.45); put(t0, np.sin(2 * np.pi * hz(bass) * t) * env(.45, .008, .16), .30, 0, 0)
    for k in (1, 2):
        for j, m in enumerate(notes): put(t0 + k * Q + j * .007 + hum(.004), pluck(hz(m), .5, .45, .985), .34 if k == 1 else .28, -.45 + .1 * j, .3)
        put(t0 + k * Q + hum(.003), filt(noise(.09), 'bandpass', [3000, 9000]) * env(.09, .004, .022), .05, .35, .2)
    if sec == 2:                                                     # sección B: acorde sostenido suave
        for j, m in enumerate(notes): put(t0, reed(m, 3 * Q * .96, .002), .05, -.3 + .3 * j, .4)
    pos = 0
    for tok in bar.split():
        m, dur = tok.split(':'); dur = float(dur)
        if m != '-':
            m = int(m); at = t0 + pos * Q + hum(.004); n = dur * Q * (.93 if dur >= 1 else .82); acc = 1 if pos == 0 else .86
            if sec == 0: put(at, reed(m, n), .30 * acc, .12, .35)
            elif sec == 1: put(at, reed(m, n), .27 * acc, .12, .35); put(at, bell(hz(m + 12), .7, .2), .10 * acc, .45, .5)
            else: put(at, reed(m - 12, n), .20 * acc, .05, .35); put(at, pluck(hz(m), .8, .6, .994), .42 * acc, .3, .45)
        pos += dur
    assert abs(pos - 3) < 1e-9, (b, bar)
ir = np.stack([filt(noise(1.3), 'lowpass', 4200) * np.exp(-T(1.3) / .3) for _ in (0, 1)], 1); ir /= np.sqrt((ir ** 2).sum(0))
w = dry.copy()
for c in (0, 1): w[:, c] += .35 * fftconvolve(send, ir[:, c])[:len(w)]
y = w[:L].copy(); y[:TAIL] += w[L:]                                    # la cola vuelve al inicio: bucle sin corte
y = np.tanh(y / np.abs(y).max() * 1.5)
save('S_Musica', y, .7, True)
# ---------- meta: mismo tema, final corto ----------
g = np.zeros(int(2.6 * SR))
for i, (at, m) in enumerate([(0, 76), (.12, 79), (.24, 84), (.42, 83), (.54, 86), (.72, 88)]):
    for x, k in ((reed(m, .75 if i == 5 else .14), .5), (bell(hz(m + 12), .8, .25), .2)): j = int(at * SR); n = min(len(x), len(g) - j); g[j:j + n] += k * x[:n]
for m in (48, 60, 64, 67, 72): x = pluck(hz(m), 1.6, .5, .997); j = int(.72 * SR); n = min(len(x), len(g) - j); g[j:j + n] += .5 * x[:n]
save('S_Meta', room(g, .8, .2), .7)
print(len(os.listdir(OUT)), 'archivos; música', round(L / SR, 2), 's')
