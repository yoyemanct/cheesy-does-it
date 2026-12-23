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


def haze():
    """Bruma de París. Entradas: P (x, z del mundo), O (x, z de la cámara), T, Alfa, Escala. Devuelve float4 (color y opacidad)."""
    return _wrap(NOISE + """
float bl(float2 p)
{
    float a = 0.5, s = 0.0;
    for (int i = 0; i < 4; i++) { s += a * n(p); p = turn(p); a *= 0.5; }
    return s;
}
float3 ocaso(float3 v)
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
float4 bruma(float2 w, float2 o, float t, float alfa, float escala)
{
    float2 e = w - o, p = w * escala + float2(t * 0.012, 0.0);
    float d = length(e), a = bl(p), b = bl(p + float2(0.22, 0.12)), l = clamp((a - b) * 3.0 + 0.5, 0.0, 1.0);
    float3 c = lerp(float3(0.24, 0.13, 0.34), float3(1.25, 0.58, 0.24), l * 0.75 + 0.12);
    c = lerp(c, ocaso(normalize(float3(e.x, d * 0.05, e.y))) * 0.9, smoothstep(250.0, 1100.0, d) * 0.7);
    return float4(c, smoothstep(0.22, 0.62, a + 0.12) * alfa * (1.0 - smoothstep(700.0, 1500.0, d)));
}
""" % vec(unit(-.40, .05, -.9)), "return f.bruma(P, O, T, Alfa, Escala);")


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


if __name__ == "__main__":  # para Tests/ver_cielo.cjs
    import json
    print(json.dumps({"cielo": {q: sky(q) for q in HOURS}, "nubes": {q: sea_color(q) for q in HOURS}, "alto": sea_height(), "bruma": haze()}))
