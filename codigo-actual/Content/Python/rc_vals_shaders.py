"""Textos HLSL del cielo del vals y de la bruma de París. Python puro: no usa Unreal.

Traducción literal de level_cielo.js (ciSky) y level_paris_v2.js (pa2Bruma). Todo en metros y en los ejes del
prototipo (x derecha, y arriba, avance -z). create_vals_materials.py los pone en nodos Custom, y
Tests/ver_cielo.cjs dibuja estos mismos textos en WebGL al lado del original.
Las funciones van dentro de un struct porque un nodo Custom solo admite el cuerpo de una función.
"""
import math


def unit(x, y, z):
    n = math.sqrt(x * x + y * y + z * z)
    return x / n, y / n, z / n


def vec(v):
    return "float3(%s)" % ", ".join("%.6f" % q for q in v)


HOURS = {
    "noche": dict(s=unit(.2, .2, -1), h=(.60, .47, .66), m=(.20, .27, .56), z=(.07, .10, .30), g=(.75, .72, .62),
                  n0=(.13, .17, .40), n1=(.66, .66, .86), v=(.12, .15, .36), stars=1, disc=1, luz=unit(.15, .75, -.6)),
    "aurora": dict(s=unit(-.24, .27, -1), h=(.24, .50, .62), m=(.10, .24, .50), z=(.04, .06, .24), g=(.30, .42, .46),
                   n0=(.07, .15, .36), n1=(.44, .68, .84), v=(.06, .12, .32), stars=1, disc=1, luz=unit(-.2, .75, -.55)),
    "alba": dict(s=unit(.16, .075, -1), h=(1.02, .66, .50), m=(.64, .50, .78), z=(.25, .34, .70), g=(1., .62, .30),
                 n0=(.34, .27, .60), n1=(1., .78, .76), v=(.38, .27, .56), stars=0, disc=2, luz=unit(.15, .5, -.85)),
}

NOISE = """
// frac(p * (123.34, 456.21)) para p entero, en centésimas exactas: sin esto, dos celdas vecinas redondean distinto y la ola se corta
float h(float2 p) { p = floor(frac(p * float2(0.34, 0.21) + 0.005) * 100.0) * 0.01; p += dot(p, p + 45.32); return frac(p.x * p.y); }
float n(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(h(i), h(i + float2(1.0, 0.0)), f.x), lerp(h(i + float2(0.0, 1.0)), h(i + 1.0), f.x), f.y);
}
float2 turn(float2 p) { return float2(1.6 * p.x - 1.2 * p.y, 1.2 * p.x + 1.6 * p.y); }
"""


def _sky_base(k):
    return """
float3 cielo(float3 v)
{
    float3 c = lerp(%s, %s, smoothstep(-0.03, 0.24, v.y));
    c = lerp(c, %s, smoothstep(0.15, 0.75, v.y));
    float b = max(dot(v, %s), 0.0);
    return c + %s * (pow(b, 60.0) * 0.20 + pow(b, 9.0) * 0.12);
}
float3 salida(float3 c) { return pow(max(c, 0.0), float3(2.1, 2.1, 2.1)) * 1.12; }
""" % (vec(k["h"]), vec(k["m"]), vec(k["z"]), vec(k["s"]), vec(k["g"]))


WAVES = """
float bil(float2 p)
{
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 4; i++) { float k = 2.0 * n(p) - 1.0; s += a * sqrt(k * k + 0.02); p = turn(p); a *= 0.46; }
    return s;
}
float alto(float2 p, float t) { return bil(p * 0.05 + t * 0.01) * 11.0 + n(p * 0.02) * 3.0; }
"""


def _wrap(functions, body):
    return "struct FRC {%s};\nFRC f;\n%s" % (functions, body)


def sky(hour):
    """Entradas: V (dirección desde la cámara, unitaria), T (segundos). Devuelve float3."""
    k = HOURS[hour]
    aurora = """
    float3 aurora(float3 v, float t)
    {
        float3 c = float3(0.0, 0.0, 0.0);
        if (v.y <= 0.02) return c;
        for (int i = 0; i < 3; i++)
        {
            float a = atan2(v.x, -v.z), q = float(i);
            float y0 = 0.16 + q * 0.13 + 0.05 * sin(a * 3.0 + q * 2.1 + t * 0.12) + 0.03 * sin(a * 7.0 - t * 0.2 + q);
            float d = v.y - y0;
            float ray = 0.55 + 0.45 * n(float2(a * 34.0 + q * 9.0 + t * 0.25, q));
            float b = smoothstep(-0.012, 0.012, d) * exp(-max(d, 0.0) * (9.0 - q * 1.5)) * ray * (0.45 + 0.55 * n(float2(a * 3.0 + t * 0.08, q * 4.0)));
            c += lerp(float3(0.12, 0.95, 0.62), float3(0.62, 0.30, 0.95), smoothstep(0.0, 0.22, d)) * b * 0.62;
        }
        return c;
    }
""" if hour == "aurora" else ""
    functions = NOISE + _sky_base(k) + aurora + """
float fbm(float2 p)
{
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 5; i++) { s += a * (1.0 - abs(2.0 * n(p) - 1.0)); p = turn(p); a *= 0.48; }
    return s;
}
float3 todo(float3 v, float t)
{
    float3 c = cielo(v)%s;
    if (v.y > 0.0)
    {
        float2 p = float2(atan2(v.x, -v.z), v.y) * 70.0;
        float2 q = frac(p) - 0.5, o = floor(p);
        float r = h(o);
        // estrellas
        c += float3(1.0, 0.95, 0.85) * (1.0 - smoothstep(0.0, 0.16, length(q - (float2(h(o + 3.0), h(o + 7.0)) - 0.5) * 0.6))) * step(0.86, r) * smoothstep(0.05, 0.3, v.y) * (0.6 + 0.4 * sin(t * 2.0 + r * 90.0)) * %.1f;
        // velos altos
        float w = fbm(v.xz / (v.y + 0.16) * 0.8 + 3.0);
        c = lerp(c, %s, smoothstep(0.62, 0.98, w) * 0.4 * smoothstep(0.04, 0.2, v.y));
    }
    float3 s = %s;
    float a = acos(clamp(dot(v, s), -1.0, 1.0));
    %s
    return salida(c);
}
""" % (" + aurora(v, t)" if aurora else "", k["stars"], "float3(1.0, 0.74, 0.66)" if k["disc"] > 1 else "float3(0.55, 0.52, 0.74)", vec(k["s"]),
       "return salida(lerp(c, float3(1.25, 1.02, 0.70), 1.0 - smoothstep(0.146, 0.152, a)));" if k["disc"] > 1 else """float3 e = normalize(cross(s, float3(0.0, 1.0, 0.0))), u = cross(e, s);
    float2 m = float2(dot(v, e), dot(v, u)) * 24.0;
    float3 luna = float3(1.05, 1.0, 0.86) * (0.92 - 0.16 * smoothstep(0.45, 0.75, n(m * 1.1 + 2.0)));
    for (int i = 0; i < 4; i++)
    {
        float2 o = float2(h(float2(float(i), 1.0)), h(float2(float(i), 5.0))) * 2.6 - 1.3;
        luna *= 1.0 - 0.13 * (1.0 - smoothstep(0.34, 0.42, length(m - o)));
    }
    c = lerp(c, luna, 1.0 - smoothstep(0.094, 0.098, a));""")
    return _wrap(functions, "return f.todo(normalize(V), T);")


def sea_height():
    """Entradas: P (x, z del mundo), T. Devuelve cuánto sube la ola, en metros."""
    return _wrap(NOISE + WAVES, "return f.alto(P, T);")


def sea_color(hour):
    """Entradas: P (x, z del mundo), O (x, z de la cámara), T. Devuelve float3."""
    k = HOURS[hour]
    return _wrap(NOISE + _sky_base(k) + WAVES + """
float3 nubes(float2 p, float2 o, float t)
{
    float e = 0.7, a = alto(p, t);
    float3 N = normalize(float3(a - alto(p + float2(e, 0.0), t), e * 1.5, a - alto(p + float2(0.0, e), t)));
    float l = clamp(dot(N, %s) * 0.75 + 0.25, 0.0, 1.0);
    float3 c = lerp(%s, %s, smoothstep(0.2, 0.95, l));
    c = lerp(c, %s, (1.0 - smoothstep(2.2, 5.5, a)) * 0.6);
    // a lo lejos se funde con el cielo
    c = lerp(c, cielo(normalize(float3(p.x - o.x, 1.0, p.y - o.y))), smoothstep(60.0, 195.0, length(p - o)));
    return salida(c);
}
""" % (vec(k["luz"]), vec(k["n0"]), vec(k["n1"]), vec(k["v"])), "return f.nubes(P, O, T);")


SUNSET = unit(-.40, .05, -.9)  # hacia el sol que se ve en París y en el puerto
DUSK = """float3 ocaso(float3 v)
{
    float3 sol = %s;
    float y = max(v.y, 0.0), a = dot(normalize(v.xz + 0.00001), normalize(sol.xz));
    float3 hor = lerp(float3(0.30, 0.15, 0.36), float3(1.3, 0.40, 0.10), smoothstep(0.15, 1.0, a));
    float3 mid = lerp(float3(0.16, 0.09, 0.30), float3(0.72, 0.20, 0.26), smoothstep(0.1, 1.0, a));
    float3 up = lerp(float3(0.030, 0.036, 0.16), float3(0.085, 0.055, 0.23), smoothstep(0.0, 1.0, a));
    float3 c = lerp(lerp(hor, mid, smoothstep(0.0, 0.17, y)), up, smoothstep(0.05, 0.36, y));
    float k = max(dot(v, sol), 0.0);
    return c * 0.62 + float3(1.0, 0.31, 0.06) * (pow(k, 60.0) * 0.5 + pow(k, 9.0) * 0.12);
}
""" % vec(SUNSET)


def haze():
    """Bruma de París. Entradas: P (x, z del mundo), O (x, z de la cámara), T, Alfa, Escala. Devuelve float4 (color y opacidad)."""
    return _wrap(NOISE + """
float bl(float2 p)
{
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 4; i++) { s += a * n(p); p = turn(p); a *= 0.5; }
    return s;
}
""" + DUSK + """float4 bruma(float2 w, float2 o, float t, float alfa, float escala)
{
    float2 e = w - o, p = w * escala + float2(t * 0.012, 0.0);
    float d = length(e), a = bl(p), b = bl(p + float2(0.22, 0.12)), l = clamp((a - b) * 3.0 + 0.5, 0.0, 1.0);
    float3 c = lerp(float3(0.24, 0.13, 0.34), float3(1.25, 0.58, 0.24), l * 0.75 + 0.12);
    c = lerp(c, ocaso(normalize(float3(e.x, d * 0.05, e.y))) * 0.9, smoothstep(250.0, 1100.0, d) * 0.7);
    return float4(c, smoothstep(0.22, 0.62, a + 0.12) * alfa * (1.0 - smoothstep(700.0, 1500.0, d)));
}
""", "return f.bruma(P, O, T, Alfa, Escala);")


def halo():
    """Esfera aditiva que imita un halo redondo. Entradas: C (color), F (coseno entre normal y cámara), S (azar), T."""
    return """float r = sqrt(saturate(1.0 - F * F)), a = 1.0 - r;
return C * (pow(a, 3.0) * 1.5 + pow(a, 14.0) * 3.2) * (0.88 + 0.12 * sin(T * (1.5 + S * 3.0) + S * 40.0));"""


def string():
    """Vaivén de una cuerda. Entradas: UV (V va de punta a punta), D (hacia arriba en el mundo), A (cm en el centro)."""
    return "return D.xyz * A * cos((UV.y - 0.5) * 3.14159265);"


def beam():
    """Haz del arco encendido: fuerte abajo y sin borde. Entradas: N, V, UV (V = 1 arriba), F."""
    return """float s = pow(abs(dot(normalize(N), normalize(V))), 2.5);
return float3(1.0, 0.42, 0.08) * F * s * pow(saturate(1.0 - UV.y), 1.6);"""


# luz ambiente del anochecer en la Plaza, medida en el prototipo sobre una bola blanca (madrid2.cjs): media y lo que cambia hacia arriba
PLAZA = (.1965, .1632, .3636), (.0353, .1265, .2627)


def plaza():
    """Cúpula de la Plaza: no sale en cámara, da la luz ambiente. Entradas: V (de la superficie a la cámara, ejes de Unreal)."""
    return "return max(%s - %s * V.z, 0.0);" % tuple(vec(q) for q in PLAZA)


# ---------- taller del relojero ----------
def linear(text, power=1.0):
    """'#rrggbb' -> color lineal, que es como lo usan los dos motores."""
    out = []
    for i in (1, 3, 5):
        c = int(text[i:i + 2], 16) / 255
        out.append((c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4) * power)
    return tuple(out)


# sala de reflejos del prototipo: color, ancho, alto, fondo, centro y fuerza de cada caja, vista desde el origen
WORKSHOP_BOXES = (("#1a2b50", 60, 40, 80, 0, 8, 0, 1), ("#3a2716", 56, 1, 78, 0, -7, 0, .8), ("#8fb4ff", 12, 20, .5, -15, 9, -38, 4.2),
                  ("#ffb14e", 14, 14, .5, 14, 7, -38, 3.4), ("#ffd9a0", 9, .5, 9, 12, 24, 12, 9), ("#ffcf94", 34, 14, .5, 4, 13, 38, 1.7),
                  ("#d9b98a", 30, .5, 22, 2, 25, -20, 1.15), ("#ffc27a", .5, 8, 20, -28, 7, 6, 1.6), ("#6f93e0", .5, 16, 20, 29, 8, -6, 1.1))
WORKSHOP_FOG = ("#203a78", 26.0, 0.085)  # color, metros hasta donde empieza y densidad: los mismos que ARCEnvironment::ApplySky
# El navegador suma estas luces sobre la imagen ya terminada y Unreal antes del tono: el exponente 1.5 (2.2 en la sombra) acerca una cosa a la otra.
# Manchas redondas: color y opacidad en el centro, en el 35 % del radio; en el borde se borran
GLOWS = {"Halo": ((255, 190, 100, .34), (255, 150, 50, .2)), "Pool": ((255, 200, 120, .75), (255, 165, 80, .35)),
         "MoonP": ((120, 165, 255, .3), (90, 135, 255, .16))}
SRGB = "float3 lin(float3 c) { return lerp(c / 12.92, pow((c + 0.055) / 1.055, float3(2.4, 2.4, 2.4)), step(0.04045, c)); }"


def workshop():
    """Cúpula del taller: no se ve desde dentro, da el relleno y los reflejos. Entradas: V (dirección, ejes del prototipo)."""
    sky_half, ground_half = linear("#7f9ff0", .3), linear("#3a2a3c", .3)
    even = tuple((s + g) / math.pi for s, g in zip(sky_half, ground_half))
    up = tuple(1.5 * (s - g) / math.pi for s, g in zip(sky_half, ground_half))
    boxes = "".join("    caja(v, %s, %s, %s, cerca, c);\n" % (vec((x, y, z)), vec((w / 2, h / 2, d / 2)), vec(linear(color, power * .72)))
                    for color, w, h, d, x, y, z, power in WORKSHOP_BOXES)
    return _wrap("""
void caja(float3 v, float3 centro, float3 medio, float3 color, inout float cerca, inout float3 c)
{
    float3 k = 1.0 / v, a = (centro - medio) * k, b = (centro + medio) * k, lo = min(a, b), hi = max(a, b);
    float entra = max(max(lo.x, lo.y), lo.z), sale = min(min(hi.x, hi.y), hi.z), t = entra > 0.0 ? entra : sale;
    if (sale > max(entra, 0.0) && t < cerca) { cerca = t; c = color; }
}
float3 todo(float3 v)
{
    float cerca = 1000000.0;
    float3 c = float3(0.0, 0.0, 0.0);
    v = normalize(v + float3(0.00001, 0.00002, 0.00003));
%s    return c + max(%s + %s * v.y, 0.0);
}
""" % (boxes, vec(even), vec(up)), "return f.todo(V);")


def glow(name):
    """Mancha de luz redonda. Entradas: UV, F."""
    a, b = GLOWS[name]
    return _wrap(SRGB + """
float3 mancha(float2 uv, float fuerza)
{
    float r = length(uv - 0.5) * 2.0, k = saturate(r / 0.35);
    float alfa = r < 0.35 ? lerp(%.4f, %.4f, k) : %.4f * saturate((1.0 - r) / 0.65);
    return lin(lerp(%s, %s, k)) * pow(alfa * fuerza, 1.5);
}
""" % (a[3], b[3], b[3], vec([q / 255 for q in a[:3]]), vec([q / 255 for q in b[:3]])), "return f.mancha(UV, F);")


def moonbeam():
    """Rayo de luna: fuerte arriba y suave en los costados. Entradas: UV (V = 1 arriba), F."""
    return "return %s * pow(0.55 * saturate(UV.y) * saturate(1.0 - abs(UV.x * 2.0 - 1.0)) * F, 1.5);" % vec(linear("#96b9ff"))


def lampcone():
    """Luz que baja de una lámpara. Entradas: UV (V = 1 arriba), F."""
    return _wrap(SRGB + """
float3 cono(float2 uv, float fuerza)
{
    float k = saturate(1.0 - uv.y);
    return lin(lerp(%s, %s, k)) * pow(0.5 * (1.0 - k) * fuerza, 1.5);
}
""" % (vec([1, 200 / 255, 120 / 255]), vec([1, 180 / 255, 90 / 255])), "return f.cono(UV, F);")


def blob():
    """Opacidad de la sombra redonda pintada bajo las cosas. Entradas: UV."""
    return """float k = saturate((length(UV - 0.5) * 2.0 - 0.234375) / 0.765625);
return 1.0 - pow(1.0 - (k < 0.5 ? lerp(0.85, 0.5, k * 2.0) : 1.0 - k), 2.2);"""


def clear(fog=None):
    """Dibujo con luz propia que la niebla no debe apagar: se le quita por adelantado lo que la niebla le hará. Entradas: C (dibujo), F, D (cm a la cámara)."""
    color, start, density = fog or WORKSHOP_FOG
    return """float paso = exp2(-max(D * 0.01 - %.2f, 0.0) * %.5f);
return max((C * F - %s * (1.0 - paso)) / paso, 0.0);""" % (start, density / 10, vec(color if isinstance(color, tuple) else linear(color)))


# ---------- puerto de los cerros ----------
# color medio del cielo a ras del mar, metros hasta donde empieza y densidad: los mismos que ARCEnvironment::ApplySky


def harbor_sky():
    """Cielo del puerto (tjSky): ocaso, nubes, estrellas, sol y luna. Entradas: V (dirección, ejes del prototipo), T."""
    return _wrap(NOISE + DUSK + """
float fb(float2 p)
{
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 5; i++) { s += a * n(p); p = turn(p); a *= 0.5; }
    return s;
}
float3 todo(float3 v, float t)
{
    float3 sol = %s, c = ocaso(v);
    float y = v.y;
    c += float3(3.4, 1.15, 0.22) * smoothstep(0.99945, 0.99965, dot(v, sol)) * step(-0.01, y);
    if (y <= 0.0) return c;
    float a = dot(normalize(v.xz), normalize(sol.xz));
    float2 q = v.xz / (y + 0.09), p = float2(q.x * 0.55 + q.y * 0.25, q.y * 1.5) + float2(t * 0.006, 3.0);
    float s = fb(p), s2 = fb(p + float2(-0.12, 0.16));
    float den = smoothstep(0.50, 0.74, s) * smoothstep(0.015, 0.09, y) * (1.0 - smoothstep(0.45, 0.85, y));
    float lit = clamp((s - s2) * 6.0 + 0.45, 0.0, 1.0);
    float3 cl = lerp(float3(0.10, 0.05, 0.17), lerp(float3(0.42, 0.12, 0.24), float3(1.25, 0.38, 0.12), smoothstep(0.2, 1.0, a)), lit * (1.0 - smoothstep(0.1, 0.6, y) * 0.55));
    c = lerp(c, cl, den * 0.8);
    float2 g = float2(atan2(v.x, v.z) * 90.0, y * 110.0), id = floor(g);
    float r = h(id);
    float2 o = float2(h(id + 7.0), h(id + 13.0)) * 0.6 + 0.2;
    c += float3(0.9, 0.85, 1.0) * (1.0 - smoothstep(0.0, 0.10, length(frac(g) - o))) * step(0.93, r) * smoothstep(0.2, 0.45, y) * (1.0 - den) * (0.6 + 0.4 * sin(t * 2.0 + r * 400.0));
    float3 mo = normalize(float3(0.62, 0.36, -0.75));
    float md = distance(v, mo), mc = distance(v, normalize(mo + float3(-0.016, 0.008, 0.0)));
    return c + float3(1.3, 1.15, 0.95) * (1.0 - smoothstep(0.0262, 0.0275, md)) * smoothstep(0.0235, 0.0255, mc) + float3(0.25, 0.2, 0.35) * exp(-md * 18.0) * 0.35;
}
""" % vec(SUNSET), "return f.todo(normalize(V), T);")


def harbor_sea(lights):
    """Mar del puerto (tjWater): refleja el ocaso y las luces del muelle, los barcos y el faro.
    Entradas: P (punto del mar), O (cámara), en metros y ejes del prototipo; T. lights: lista de [x, y, z]."""
    each = "".join("    c += luz(%s, w, o, a, pl, g.x, brillo);\n" % vec(q) for q in lights)
    return _wrap(NOISE + DUSK + """
float3 luz(float3 q, float3 w, float3 o, float2 a, float pl, float gx, float brillo)
{
    float2 e = q.xz - o.xz;
    float ql = length(e);
    float2 b = e / ql;
    float off = abs(a.x * b.y - a.y * b.x) * pl + gx * 3.0;
    float along = (1.0 - smoothstep(ql - 6.0, ql + 2.0, pl)) * exp(-max(0.0, ql - pl) / (18.0 + (q.y - w.y) * 2.2));
    return float3(1.0, 0.55, 0.2) * exp(-off * off * 0.10) * along * brillo;
}
float3 mar(float3 w, float3 o, float t)
{
    float3 e = w - o, sol = SOL;
    float d = length(e), fd = 1.0 / (1.0 + d * 0.0016);
    float3 v = e / d;
    float2 p = w.xz;
    float2 g = float2(n(p * float2(0.035, 0.13) + t * 0.25) - 0.5, n(p * float2(0.05, 0.17) + 9.0 - t * 0.3) - 0.5)
        + 0.6 * float2(n(p * float2(0.12, 0.45) + t * 0.6) - 0.5, n(p * float2(0.14, 0.5) + 4.0 - t * 0.7) - 0.5);
    float3 N = normalize(float3(g.x * 0.16 * fd, 1.0, g.y * 0.34 * fd)), r = reflect(v, N);
    r.y = abs(r.y) + 0.015;
    float fr = 0.16 + 0.84 * pow(1.0 - max(dot(-v, N), 0.0), 3.0);
    float3 c = lerp(float3(0.018, 0.028, 0.075), ocaso(normalize(r)), clamp(fr, 0.0, 1.0) * 0.82);
    c += float3(2.6, 1.0, 0.32) * pow(max(dot(normalize(r), normalize(float3(sol.x, 0.07, sol.z))), 0.0), 420.0) * 1.1;
    float2 a = normalize(v.xz);
    float pl = length(e.xz), brillo = 0.35 + 1.1 * n(p * float2(0.1, 0.8) + t);
LUCES
    // el material no lleva la niebla de Unreal: la distancia ya va aquí
    return lerp(c, ocaso(normalize(float3(v.x, 0.03, v.z))) * 0.75, (1.0 - exp(-max(d - 500.0, 0.0) / 1500.0)) * 0.85);
}
""".replace("LUCES\n", each).replace("SOL;", vec(SUNSET) + ";"), "return f.mar(P, O, T);")


def harbor_beam():
    """Haz del faro. Entradas: N, V, UV (V = 1 en la punta, a 620 m), F."""
    return """float e = pow(abs(dot(normalize(N), normalize(V))), 1.6);
return float3(1.0, 0.48, 0.24) * e * pow(saturate(1.0 - UV.y), 2.4) * smoothstep(0.0, 0.02, UV.y) * F;"""


FLAG = (6.0, 4.0)  # ancho y alto en metros


def harbor_flag():
    """Tela de la bandera: cuánto se mueve cada punto, en metros (ancho, alto, fondo). Entradas: UV (V = 1 arriba), S (fase)."""
    return _wrap("""
float3 punto(float2 uv, float s)
{
    float v = (uv.y - 0.5) * %.1f, e = pow(max(uv.x, 0.00001), 0.8), w = uv.x * 7.2 - s * 2.0 + v * 0.22;
    return float3(-0.035 * uv.x * %.1f * e, -0.08 * uv.x * uv.x * %.1f + 0.05 * sin(w * 0.9) * e, e * (0.42 * sin(w) + 0.16 * sin(w * 2.1 + 1.0)));
}
""" % (FLAG[1], FLAG[0], FLAG[1]), "return f.punto(UV, S);")


def harbor_flag_normal():
    """Hacia dónde mira la tela, en ejes del prototipo. Entradas: UV, S."""
    width, high = FLAG
    code = harbor_flag()
    head = code[:code.rindex("return ")]
    return head + """float2 q = float2(clamp(UV.x, 0.01, 0.99), UV.y);
float3 du = (f.punto(q + float2(0.01, 0.0), S) - f.punto(q - float2(0.01, 0.0), S)) / 0.02 + float3(%.1f, 0.0, 0.0);
float3 dv = (f.punto(q + float2(0.0, 0.01), S) - f.punto(q - float2(0.0, 0.01), S)) / 0.02 + float3(0.0, %.1f, 0.0);
return normalize(cross(du, dv));""" % (width, high)


if __name__ == "__main__":  # para Tests/ver_cielo.cjs
    import json
    print(json.dumps({"cielo": {q: sky(q) for q in HOURS}, "nubes": {q: sea_color(q) for q in HOURS}, "alto": sea_height(), "bruma": haze()}))
