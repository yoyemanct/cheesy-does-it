"""Mide un WAV grabado con -RCAudioOut (coma flotante de 32 bits). Solo biblioteca estándar.
Uso: python medir_audio.py grabacion.wav [--desde s] [--hasta s] [--bucle original.wav volumen]
RMS y sonoridad (ponderación K, BS.1770, sin puertas) en dB; pico; energía sobre 4 kHz; saltos entre muestras."""
import array, math, struct, sys


def leer(ruta):
    d = open(ruta, 'rb').read()
    at, fmt = 12, None
    while at < len(d) - 8:
        tag, n = d[at:at + 4], struct.unpack_from('<I', d, at + 4)[0]
        if tag == b'fmt ': fmt = struct.unpack_from('<HHIIHH', d, at + 8)
        if tag == b'data':
            a = array.array('f' if fmt[0] == 3 else 'h'); a.frombytes(d[at + 8:at + 8 + n - n % (fmt[1] * fmt[5] // 8)])
            return ([x / 32768 for x in a] if fmt[0] == 1 else a), fmt[1], fmt[2]
        at += 8 + n + n % 2
    raise SystemExit('sin datos: ' + ruta)


def biquad(x, b0, b1, b2, a1, a2):
    y, z1, z2 = [], 0.0, 0.0
    for v in x:
        o = b0 * v + z1; z1 = b1 * v - a1 * o + z2; z2 = b2 * v - a2 * o; y.append(o)
    return y


def db(e): return 10 * math.log10(e) if e > 1e-14 else -140.0
def media(x): return sum(v * v for v in x) / max(1, len(x))


def pasoalto(f, sr):
    w = 2 * math.pi * f / sr; c = math.cos(w); al = math.sin(w) / math.sqrt(2); a0 = 1 + al
    return (1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - al) / a0


def main():
    a = sys.argv[1:]; op = lambda k, v: float(a[a.index(k) + 1]) if k in a else v
    x, ch, sr = leer(a[0]); n = len(x) // ch
    suena = next((m // ch for m in range(0, len(x), ch) if abs(x[m]) > 1e-4), 0)  # sin el silencio de la carga
    i, j = int(op('--desde', suena / sr) * sr), min(n, int(op('--hasta', 1e9) * sr))
    can = [x[c + i * ch:j * ch:ch] for c in range(min(ch, 2))]
    rms = db(sum(map(media, can)) / len(can)); pico = max(max(abs(v) for v in c) for c in can)
    K1 = (1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585)
    K2 = (1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621)
    k = [biquad(biquad(c, *K1), *K2) for c in can]; h = pasoalto(4000, sr)
    alto = db(sum(media(biquad(biquad(c, *h), *h)) for c in can) / len(can))
    salto = max(max(abs(c[m] - c[m - 1]) for m in range(1, len(c))) for c in can)
    print('%s %.1f-%.1f s | RMS %.1f dB | sonoridad %.1f LUFS | pico %.4f | >4 kHz %.1f dB | salto max %.4f' % (
        a[0].replace('\\', '/').split('/')[-1], i / sr, j / sr, rms, -0.691 + db(sum(map(media, k))), pico, alto, salto))
    if '--bucle' in a:
        # compara con el original repetido: un corte o un clic aparece como diferencia
        o, oc, osr = leer(a[a.index('--bucle') + 1]); vol = float(a[a.index('--bucle') + 2]); L = len(o) // oc
        g, of = can[0], o[0::oc]; ini = 0; best = None
        t0 = ini + sr * 2
        for lag in range(-4000, 4000):
            s = sum(g[t0 + q] * of[(t0 + q - lag) % L] for q in range(0, 3000, 25)) if t0 + 3000 < len(g) else 0
            if best is None or s > best[0]: best = (s, lag)
        lag = best[1]; w = sr // 20; e = []
        # la ganancia fija del motor no es un error: se ajusta y se informa
        r = range(t0, min(t0 + sr * 10, len(g)), 3); vol = sum(g[m] * of[(m - lag) % L] for m in r) / sum(of[(m - lag) % L] ** 2 for m in r)
        for b in range(ini, len(g) - w, w):
            num = sum((g[m] - vol * of[(m - lag) % L]) ** 2 for m in range(b, b + w, 4)); e.append(db(num * 4 / w) - db(vol * vol * media([of[(m - lag) % L] for m in range(b, b + w, 4)])))
        uniones = [(lag + L * r - ini) / sr for r in range(1, 40) if lag + L * r < len(g)]
        en = [max(e[max(0, int(u * 20) - 2):int(u * 20) + 3]) for u in uniones]
        print('  ganancia medida %.4f | bucle %.3f s, uniones %d | error frente a la musica: tipico %.1f dB, peor %.1f dB, en las uniones %s' % (vol, L / osr, len(uniones), sorted(e)[len(e) // 2], max(e), ' '.join('%.1f' % v for v in en[:8])))


main()
