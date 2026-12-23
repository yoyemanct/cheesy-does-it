"""Cheesy Does It: textos HLSL de la cueva (La catedral de queso). Los usa create_cave_materials.py.

Traducen el material único del prototipo (escenarios/cueva2/level_cueva2.js). Trabajan en los ejes del prototipo y en metros;
create_cave_materials.py convierte la entrada y la normal de salida. Tests/ver_cueva.cjs los ejecuta en WebGL y los compara con el prototipo.
"""

# haces de sol: x, avance, altura del punto iluminado y radio
SUN = (-0.5, 0.72, 0.48)
SHAFTS = ((0, 2.5, 6, 5.2), (0, 31.6, 6, 3.7), (17.6, 40.2, 6, 4.6), (18, 53.4, 6, 3.2), (18, 81, 6.8, 4.6), (18, 111.4, 6.2, 3.8), (9, 135, 14, 25), (-27, 78, -28, 13))


def _wrap(functions, final):
    return "struct FRC {" + functions + "};\nFRC f;\n" + final


def _shafts():
    k = sum(v * v for v in SUN) ** 0.5
    d = [v / k for v in SUN]
    flat = [(x - d[0] * y / d[1], -f - d[2] * y / d[1], r) for x, f, y, r in SHAFTS]
    lines = "".join("    d = min(d, length(q - float2(%.4f, %.4f)) / %.2f);\n" % s for s in flat)
    return """
float3 sol() { return float3(%.5f, %.5f, %.5f); }
float2 plano(float3 p) { float3 s = sol(); return p.xz - s.xz * (p.y / s.y); }
float cerca(float2 q)
{
    float d = 99.0;
%s    return d;
}
""" % (d[0], d[1], d[2], lines)


FOG = """
float3 niebla(float3 c, float3 p, float3 o)
{
    float3 v = p - o;
    float d = length(v);
    float3 r = v / d;
    float a = 1.0 - exp(-max(d - 10.0, 0.0) * 0.0050);
    float m = smoothstep(-5.0, -27.0, p.y);
    a += (1.0 - a) * m * (1.0 - exp(-d * 0.011)) * 0.8;
    float k = max(dot(r, normalize(float3(18.0, 8.0, -138.0) - o)), 0.0);
    float3 n = lerp(float3(0.012, 0.040, 0.052), float3(0.05, 0.125, 0.15), smoothstep(-0.32, 0.30, r.y));
    n += float3(0.17, 0.10, 0.034) * pow(k, 14.0) + float3(0.05, 0.055, 0.045) * pow(k, 3.0);
    return lerp(c, n, min(a, 0.9));
}
""".replace("smoothstep(-5.0, -27.0, p.y)", "(1.0 - smoothstep(-27.0, -5.0, p.y))")

MASK = """
float haz(Texture2D Ruido, SamplerState RuidoSampler, float3 p, float2 gx, float2 gy)
{
    float2 q = plano(p);
    float4 t = Ruido.SampleGrad(RuidoSampler, q * 0.05, gx * 0.05, gy * 0.05);
    float4 u = Ruido.SampleGrad(RuidoSampler, q * 0.021 + 0.3, gx * 0.021, gy * 0.021);
    // cada haz tiene su radio: el borde irregular se suma a la distancia ya dividida
    float m = 1.0 - smoothstep(0.72, 1.02, cerca(q) + (t.x - 0.5) * 0.34);
    return m * lerp(0.62, 1.12, smoothstep(0.25, 0.6, u.x * 0.55 + t.y * 0.45));
}
"""

AMBIENT = """
// relleno del prototipo (cielo falso y luz de arriba) sobre un blanco mate, medido y ajustado a nueve términos
float3 relleno(float3 n)
{
    float3 c = float3(0.0, 0.0, 0.0);
    c += float3(0.1471, 0.1591, 0.1753) * 1.0;
    c += float3(-0.0181, -0.0226, -0.0243) * n.x;
    c += float3(0.1310, 0.1794, 0.2099) * n.y;
    c += float3(-0.0146, -0.0091, -0.0015) * n.z;
    c += float3(-0.0481, -0.0581, -0.0606) * n.x * n.y;
    c += float3(0.0098, 0.0139, 0.0168) * n.y * n.z;
    c += float3(-0.0351, -0.0398, -0.0390) * n.z * n.x;
    c += float3(-0.0028, -0.0054, -0.0028) * (n.x * n.x - n.z * n.z);
    c += float3(0.0245, 0.0339, 0.0377) * (3.0 * n.y * n.y - 1.0);
    return max(c, float3(0.0, 0.0, 0.0));
}
"""
PALETTE = """
float4 paleta(float i)
{
    if (i < 0.5) return float4(0.218, 0.110, 0.044, 0.800);
    if (i < 1.5) return float4(0.137, 0.069, 0.029, 0.800);
    if (i < 2.5) return float4(0.284, 0.159, 0.067, 0.800);
    if (i < 3.5) return float4(0.125, 0.063, 0.025, 0.800);
    if (i < 4.5) return float4(0.078, 0.040, 0.017, 0.800);
    if (i < 5.5) return float4(0.397, 0.227, 0.080, 0.800);
    if (i < 6.5) return float4(0.162, 0.091, 0.038, 0.800);
    if (i < 7.5) return float4(0.068, 0.028, 0.010, 0.800);
    if (i < 8.5) return float4(0.362, 0.111, 0.014, 0.620);
    if (i < 9.5) return float4(0.573, 0.235, 0.036, 0.620);
    if (i < 10.5) return float4(0.365, 0.272, 0.127, 0.800);
    if (i < 11.5) return float4(0.468, 0.375, 0.209, 0.800);
    if (i < 12.5) return float4(0.162, 0.009, 0.004, 0.340);
    if (i < 13.5) return float4(0.227, 0.017, 0.005, 0.340);
    if (i < 14.5) return float4(0.170, 0.009, 0.004, 0.340);
    if (i < 15.5) return float4(0.239, 0.017, 0.006, 0.340);
    if (i < 16.5) return float4(0.309, 0.095, 0.012, 0.620);
    if (i < 17.5) return float4(0.490, 0.201, 0.031, 0.620);
    return float4(0.5, 0.5, 0.5, 0.8);
}
"""

TRI = """
float4 tri(Texture2D Ruido, SamplerState RuidoSampler, float3 p, float3 w, float s, float3 dx, float3 dy)
{
    float3 q = p * s;
    dx *= s; dy *= s;
    return Ruido.SampleGrad(RuidoSampler, q.zy, dx.zy, dy.zy) * w.x + Ruido.SampleGrad(RuidoSampler, q.xz, dx.xz, dy.xz) * w.y + Ruido.SampleGrad(RuidoSampler, q.xy, dx.xy, dy.xy) * w.z;
}
float3 rel(Texture2D Relieve, SamplerState RelieveSampler, float3 p, float3 w, float s, bool fino, float3 dx, float3 dy)
{
    float3 q = p * s;
    dx *= s; dy *= s;
    float4 a = Relieve.SampleGrad(RelieveSampler, q.zy, dx.zy, dy.zy), b = Relieve.SampleGrad(RelieveSampler, q.xz, dx.xz, dy.xz), c = Relieve.SampleGrad(RelieveSampler, q.xy, dx.xy, dy.xy);
    float2 x = (fino ? a.zw : a.xy) * 2.0 - 1.0, y = (fino ? b.zw : b.xy) * 2.0 - 1.0, z = (fino ? c.zw : c.xy) * 2.0 - 1.0;
    return float3(0.0, x.y, x.x) * w.x + float3(y.x, 0.0, y.y) * w.y + float3(z.xy, 0.0) * w.z;
}
"""

SURFACE = """
float3 color, normal, brillo;
float aspereza, metal, corte;
void pieza(Texture2D Ruido, SamplerState RuidoSampler, Texture2D Relieve, SamplerState RelieveSampler, float3 mundo, float3 sitio, float3 gn, float2 U0, float2 U1, float2 U2, float2 U3, float3 ojo, float t, float3 dx, float3 dy)
{
    float k = floor(U1.x + 0.002), sem = saturate((U1.x - k) / 0.98), dato = U1.y;
    float3 w = pow(abs(gn), float3(4.0, 4.0, 4.0));
    w /= w.x + w.y + w.z;
    bool conDibujo = (k > 1.5 && k < 2.5) || (k > 4.5 && k < 5.5);
    float4 tono = conDibujo ? paleta(U3.x) : float4(U2.x, U2.y, U3.x, U3.y);
    float2 uv = U2;
    float3 c = tono.rgb, p = sitio + float3(37.0, 11.0, 23.0) * sem;
    float lh = 1.0;
    normal = gn; aspereza = tono.a; metal = 0.0; brillo = float3(0.0, 0.0, 0.0); corte = 1.0;
    if (k < 0.5) // roca
    {
        if (dato > 0.5 && mundo.y > 15.0) // techo: agujeros por donde entra el sol
        {
            float n = (tri(Ruido, RuidoSampler, mundo, w, 0.05, dx, dy).x - 0.5) * 0.7 + (tri(Ruido, RuidoSampler, mundo, w, 0.23, dx, dy).x - 0.5) * 0.28;
            float d = cerca(plano(mundo)) + n;
            corte = step(1.02, d);
            c *= 1.0 + 3.0 * (1.0 - smoothstep(1.02, 1.7, d));
        }
        float4 a = tri(Ruido, RuidoSampler, p, w, 0.047, dx, dy), b = tri(Ruido, RuidoSampler, p, w, 0.21, dx, dy);
        float cr = max(a.y * 0.8, b.y);
        c *= lerp(0.48, 1.42, a.x * 0.55 + b.x * 0.45) * (1.0 - 0.62 * smoothstep(0.62, 0.95, cr));
        float st = 0.5 + 0.5 * sin(p.y * 1.7 + a.x * 9.0);
        c *= lerp(float3(0.88, 0.92, 0.98), float3(1.12, 1.05, 0.93), st * b.x * 1.4);
        normal = gn + rel(Relieve, RelieveSampler, p, w, 0.047, false, dx, dy) * 0.85 + rel(Relieve, RelieveSampler, p, w, 0.21, false, dx, dy) * 0.75;
        float wet = smoothstep(0.55, 0.75, a.z) * 0.7;
        aspereza = lerp(0.92, 0.42, wet);
        c *= 1.0 - 0.3 * wet;
        lh = 0.75 + 0.5 * b.x;
    }
    else if (k < 1.5 || k > 4.5 && k < 5.5) // corteza de queso
    {
        float4 a = tri(Ruido, RuidoSampler, p, w, 0.16, dx, dy), b = tri(Ruido, RuidoSampler, p, w, 0.62, dx, dy), e = tri(Ruido, RuidoSampler, p + 6.727273, w, 0.055, dx, dy);
        c *= lerp(0.66, 1.28, a.x * 0.6 + b.z * 0.4);
        float bl = smoothstep(0.44, 0.86, e.x * 0.6 + a.z * 0.25 + b.x * 0.15) * step(0.45, tono.a);
        c = lerp(c, lerp(c * 1.35, float3(0.55, 0.47, 0.33), 0.55) * (0.8 + 0.35 * b.x), bl * 0.7);
        c *= 1.0 - 0.45 * smoothstep(0.66, 0.95, b.y);
        normal = gn + rel(Relieve, RelieveSampler, p, w, 0.16, false, dx, dy) * 0.25 + rel(Relieve, RelieveSampler, p, w, 0.62, true, dx, dy) * 0.38;
        aspereza = clamp(tono.a + (b.x - 0.5) * 0.3, 0.15, 1.0);
        if (dato < -0.5) // la rueda gigante: marcas de tela
        {
            float2 q = sitio.xy;
            float s = smoothstep(0.35, 0.6, e.z), l = min(abs(frac((q.x + q.y) * 0.42) - 0.5), abs(frac((q.x - q.y) * 0.42) - 0.5)), g = 1.0 - smoothstep(0.0, 0.13, l);
            c *= 1.0 - 0.34 * g * (1.0 - s * 0.7);
            normal += float3(0.0, 0.35 * g * (1.0 - s) * (b.x - 0.5), 0.0);
        }
        if (k > 4.5 && gn.y > 0.7) // tapa del camino: surcos tallados
        {
            float r = length(uv), R = dato, an = atan2(uv.y, uv.x);
            float g1 = 1.0 - smoothstep(0.02, 0.07, abs(r - R * 0.80)), g2 = 1.0 - smoothstep(0.015, 0.05, abs(r - R * 0.75)), sp = abs(sin(an * 4.0)) * r;
            float g3 = (1.0 - smoothstep(0.10, 0.22, sp)) * smoothstep(0.27, 0.30, r / R) * (1.0 - smoothstep(0.71, 0.73, r / R)), g4 = 1.0 - smoothstep(0.02, 0.07, abs(r - R * 0.27));
            c *= 1.0 - 0.58 * max(max(g1, g2), max(g3, g4));
            c = lerp(c, c * float3(1.25, 1.12, 0.9), step(R * 0.82, r) * 0.8);
        }
        lh = 0.8 + 0.4 * b.x;
    }
    else if (k < 2.5) // madera
    {
        float2 ux = ddxUV, uy = ddyUV, s1 = float2(0.05, 0.9), s2 = float2(0.21, 2.7);
        float4 a = Ruido.SampleGrad(RuidoSampler, uv * s1 + sem * 7.0, ux * s1, uy * s1), b = Ruido.SampleGrad(RuidoSampler, uv * s2 + sem * 3.0, ux * s2, uy * s2);
        c *= lerp(0.55, 1.35, a.x * 0.5 + b.x * 0.5) * (1.0 - 0.5 * smoothstep(0.6, 0.95, b.y));
        float2 g = Relieve.SampleGrad(RelieveSampler, uv * s2 + sem * 3.0, ux * s2, uy * s2).xy * 2.0 - 1.0;
        normal = gn + (abs(gn.y) > 0.6 ? float3(g.y, 0.0, g.y) : float3(0.0, g.y, 0.0)) * 0.5;
        aspereza = 0.78;
    }
    else if (k < 3.5) // metal
    {
        float4 b = tri(Ruido, RuidoSampler, p, w, 0.7, dx, dy);
        c *= lerp(0.6, 1.3, b.x);
        normal = gn + rel(Relieve, RelieveSampler, p, w, 0.7, true, dx, dy) * 0.2;
        aspereza = 0.38 + 0.3 * b.x;
        metal = 0.85;
    }
    else if (k < 4.5) // pasta con luz por dentro
    {
        float4 a = tri(Ruido, RuidoSampler, p, w, 0.11, dx, dy), b = tri(Ruido, RuidoSampler, p, w, 0.5, dx, dy);
        c *= lerp(0.8, 1.14, a.x * 0.6 + b.x * 0.4);
        normal = gn + rel(Relieve, RelieveSampler, p, w, 0.11, true, dx, dy) * 0.16 + rel(Relieve, RelieveSampler, p, w, 0.5, true, dx, dy) * 0.16;
        aspereza = 0.45 + 0.2 * b.x;
        brillo = c * float3(1.0, 0.62, 0.24) * dato * (0.72 + 0.5 * a.x);
    }
    else // sillar
    {
        float4 a = tri(Ruido, RuidoSampler, p, w, 0.19, dx, dy), b = tri(Ruido, RuidoSampler, p, w, 0.75, dx, dy);
        c *= lerp(0.62, 1.32, a.x * 0.5 + b.x * 0.5) * (1.0 - 0.5 * smoothstep(0.7, 0.95, b.y));
        normal = gn + rel(Relieve, RelieveSampler, p, w, 0.19, false, dx, dy) * 0.35 + rel(Relieve, RelieveSampler, p, w, 0.75, false, dx, dy) * 0.55;
        c = lerp(c, float3(0.07, 0.105, 0.035) * (0.7 + 0.8 * b.x), smoothstep(0.62, 0.8, a.z) * smoothstep(0.3, 0.9, gn.y) * 0.55);
        aspereza = lerp(0.86, 0.5, smoothstep(0.5, 0.75, a.x) * 0.6);
        lh = 0.75 + 0.5 * b.x;
    }
    normal = normalize(normal);
    color = c;
    // faroles y velas, horneados por vértice, y relleno con su sombra de contacto
    brillo += c * float3(1.0, 0.50, 0.17) * U0.y * (0.95 + 0.05 * sin(t * 7.0 + mundo.x * 0.7 + mundo.z)) * lh;
    float3 v = normalize(ojo - mundo), f0 = lerp(float3(0.04, 0.04, 0.04), c, metal);
    brillo += relleno(normal) * c * (1.0 - metal) * U0.x + relleno(reflect(-v, normal)) * f0 * (1.0 - 0.4 * aspereza) * U0.x * U0.x;
}
"""


def surface():
    """Roca, queso, madera, metal, pasta y sillares. Entradas: Ruido, Relieve, W y L (mundo y sitio propio, metros), N, U0 a U3, O, T,
    DX, DY (derivadas de L) y GU, GV (derivadas de U2). Van por fuera porque Nanite sombrea en cómputo y allí las saca el motor.

    Devuelve el color; por las salidas añadidas: Normal (ejes del prototipo), Aspereza, Metal, Brillo y Corte (0 = agujero)."""
    code = SURFACE.replace("float2 ux = ddxUV, uy = ddyUV, ", "float2 ux = gu, uy = gv, ").replace("float3 dx, float3 dy)\n{", "float3 dx, float3 dy, float2 gu, float2 gv)\n{")
    return _wrap(_shafts() + AMBIENT + PALETTE + TRI + code, """f.pieza(Ruido, RuidoSampler, Relieve, RelieveSampler, W, L, normalize(N), U0, U1, U2, U3, O, T, DX, DY, GU, GV);
Normal = f.normal; Aspereza = f.aspereza; Metal = f.metal; Brillo = f.brillo; Corte = f.corte;
return f.color;""")


def sun_mask():
    """Recorta el sol en ocho haces (función de luz). Entradas: Ruido, W."""
    return _wrap(_shafts() + MASK, "float2 q = f.plano(W);\nreturn f.haz(Ruido, RuidoSampler, W, ddx(q), ddy(q));")


def fog():
    """Niebla de la cueva, sobre la imagen ya iluminada. Entradas: C, W, O, D (profundidad en metros)."""
    # más allá de 700 m está la cúpula: en el prototipo es un color liso
    return _wrap(FOG, "return D > 700.0 ? float3(0.1144, 0.2918, 0.3372) : f.niebla(C, W, O);")


def ambient_sky():
    """Cúpula que solo sirve para el relleno del ratón y las piezas sueltas. Entradas: V (dirección, ejes del prototipo)."""
    return _wrap(AMBIENT, "return f.relleno(normalize(V));")


LAKE = """
float3 lago(Texture2D Ruido, SamplerState RuidoSampler, Texture2D Relieve, SamplerState RelieveSampler, Texture2D Reflejo, SamplerState ReflejoSampler, float3 w, float3 o, float t, float2 gx, float2 gy)
{
    float3 v = o - w;
    float d = length(v);
    v /= d;
    float2 a = Relieve.SampleGrad(RelieveSampler, w.xz * 0.035 + float2(t * 0.006, t * 0.004), gx * 0.035, gy * 0.035).zw + Relieve.SampleGrad(RelieveSampler, w.xz * 0.09 - float2(t * 0.010, -t * 0.007), gx * 0.09, gy * 0.09).zw - 1.0;
    a *= 1.0 - smoothstep(40.0, 330.0, d);
    float3 N = normalize(float3(a.x * 0.10, 1.0, a.y * 0.10)), r = reflect(-v, normalize(float3(a.x * 0.035, 1.0, a.y * 0.07)));
    r.y = max(r.y, 0.004);
    // el reflejo está sacado desde un punto del lago: se corrige con la caja de la cueva
    float3 i = 1.0 / (abs(r) + 0.0001), c0 = float3(0.0, -27.5, -76.0), lo = float3(-46.0, -28.0, -200.0), hi = float3(64.0, 42.0, 34.0);
    float3 h = float3(r.x > 0.0 ? hi.x - w.x : w.x - lo.x, hi.y - w.y, r.z > 0.0 ? hi.z - w.z : w.z - lo.z) * i;
    float l = max(min(h.x, min(h.y, h.z)), 1.0);
    float3 q = normalize(w + r * l - c0);
    float2 uv = float2(atan2(q.x, -q.z) / 6.2831853 + 0.5, 1.0 - asin(clamp(q.y, 0.0, 1.0)) / 1.5707963);
    float4 s = Reflejo.SampleGrad(ReflejoSampler, uv, float2(0.0005, 0.0), float2(0.0, 0.001));
    float3 R = s.rgb * s.rgb * 4.0;
    // la niebla del reflejo, vista desde la cámara bajo el agua
    float3 od = float3(o.x, 2.0 * w.y - o.y, o.z);
    R = niebla(R, w + r * s.a * 250.0, od);
    float F = 0.05 + 0.95 * pow(1.0 - max(dot(N, v), 0.0), 3.1);
    float3 c = lerp(float3(0.006, 0.030, 0.034), R * float3(0.80, 0.95, 1.0), clamp(F * 1.25, 0.0, 0.92));
    c += float3(0.05, 0.10, 0.105) * haz(Ruido, RuidoSampler, w, gx, gy) * 1.6;
    float ms = Ruido.SampleGrad(RuidoSampler, w.xz * 0.008 + float2(t * 0.0016, 0.0), gx * 0.008, gy * 0.008).x * 0.6 + Ruido.SampleGrad(RuidoSampler, w.xz * 0.02 - float2(t * 0.002, t * 0.001), gx * 0.02, gy * 0.02).x * 0.4;
    c = lerp(c, niebla(c, w, o), 0.42);
    return lerp(c, float3(0.055, 0.135, 0.155), smoothstep(0.45, 0.78, ms) * 0.5);
}
"""


def lake():
    """Lago con reflejo horneado y bruma. Entradas: Ruido, Relieve, Reflejo, W, O, T."""
    return _wrap(_shafts() + FOG + MASK + LAKE, "return f.lago(Ruido, RuidoSampler, Relieve, RelieveSampler, Reflejo, ReflejoSampler, W, O, T, ddx(W.xz), ddy(W.xz));")


# El navegador suma estas luces después del tono y Unreal antes: con esta curva quedan parecidas
SOFT = "return pow(max(c, float3(0.0, 0.0, 0.0)), float3(1.6, 1.6, 1.6)) * 1.2 * F;"


def beams():
    """Haces visibles. Entradas: Ruido, W, O, N, U0 (vuelta, metros), U1 (fuerza, 0 a 1 de largo), T, F."""
    return _wrap(_shafts() + """
float3 rayo(Texture2D Ruido, SamplerState RuidoSampler, float3 w, float3 o, float3 n, float2 u, float2 k, float t, float2 dx, float2 dy, float2 ex, float2 ey)
{
    float3 v = normalize(o - w), s = sol();
    float g = abs(dot(normalize(n), normalize(v - s * dot(v, s))));
    float a = pow(max(g, 0.0001), 2.4), e = Ruido.SampleGrad(RuidoSampler, float2(u.x * 2.0 + k.x, u.y * 0.004 + t * 0.004), dx, dy).x;
    float e2 = Ruido.SampleGrad(RuidoSampler, w.xz * 0.03 + float2(t * 0.01, w.y * 0.02), ex, ey).x, d = length(o - w);
    a *= smoothstep(0.2, 0.75, e) * (0.65 + 0.7 * e2);
    a *= smoothstep(0.0, 7.0, u.y) * (1.0 - smoothstep(0.75, 1.0, k.y)) * smoothstep(2.5, 14.0, d) * exp(-d * 0.0028);
    return float3(0.62, 0.80, 0.84) * a * k.x;
}
""", """float2 q = float2(U0.x * 2.0, U0.y * 0.004), z = W.xz * 0.03 + float2(0.0, W.y * 0.02);
float3 c = f.rayo(Ruido, RuidoSampler, W, O, N, U0, U1, T, ddx(q), ddy(q), ddx(z), ddy(z));
""" + SOFT)


def halo():
    """Resplandor cálido alrededor de la meta. Entradas: U0, U1 (0 el fuerte, 1 el ancho), W, O, F."""
    return """float2 u = U0 * 2.0 - 1.0;
float a = pow(max(1.0 - length(u), 0.0), 1.7) * smoothstep(2.0, 14.0, length(O - W));
float3 c = lerp(float3(1.0, 0.4342, 0.0685) * 0.62, float3(1.0, 0.3515, 0.0513) * 0.20, U1.x) * a;
""" + SOFT


def fall():
    """Cascada. Entradas: Ruido, U0, T, F."""
    return """float2 u = U0, dx = ddx(U0), dy = ddy(U0), s1 = float2(0.7, 0.55), s2 = float2(2.3, 0.9);
float a = Ruido.SampleGrad(RuidoSampler, u * s1 + float2(0.0, T * 0.16), dx * s1, dy * s1).x * Ruido.SampleGrad(RuidoSampler, u * s2 + float2(0.4, T * 0.27), dx * s2, dy * s2).x;
a = smoothstep(0.10, 0.55, a) * smoothstep(0.0, 0.25, u.x) * (1.0 - smoothstep(0.75, 1.0, u.x)) * (1.0 - smoothstep(0.93, 1.0, u.y));
a += (1.0 - smoothstep(0.0, 0.16, u.y)) * 0.35 * smoothstep(0.0, 0.4, u.x) * (1.0 - smoothstep(0.6, 1.0, u.x));
float3 c = float3(0.42, 0.60, 0.64) * a * 1.25;
""" + SOFT


STRENGTH = {"haces": 1.45, "halo": 1.5, "cascada": 1.15, "llama": 0.85, "motas": 1.0}  # ajustadas mirando Tests/ver_cueva.cjs
GLOW_SIZE = 2.4  # la esfera de cada llama mide esto por su tamaño: deja sitio para que de lejos se agrande


def glow():
    """Llamas y faroles. Entradas: S (coseno con la cámara, 1 en el centro), D (metros), R (azar), T, F."""
    return """float r = sqrt(saturate(1.0 - S * S)) * %.1f / (1.5 + D * 0.012);
float p = 0.9 + 0.1 * sin(T * 8.0 + R * 40.0), a = exp(-D * 0.0045), e = max(1.0 - r, 0.0);
float k = exp(-r * r * 90.0) * 1.6 + exp(-r * 7.5) * 0.75 + e * e * 0.10;
float3 c = (float3(1.0, 0.66, 0.28) * k * p + float3(1.0, 0.9, 0.7) * exp(-r * r * 160.0)) * a * step(r, 1.0);
""" % GLOW_SIZE + SOFT


def motes():
    """Polvo en los haces. Entradas: U0 (x = azar), S (coseno con la cámara), D (metros), T, F."""
    return """float s = U0.x, a = (0.35 + 0.65 * sin(T * (0.5 + s) + s * 90.0) * 0.5 + 0.3) * (1.0 - smoothstep(8.0, 60.0, D)) * smoothstep(1.0, 2.5, D);
float3 c = float3(1.0, 0.93, 0.78) * max(a, 0.0) * 0.7 * S * S;
""" + SOFT


def motes_offset():
    """Vaivén del polvo y tamaño mínimo de lejos, en metros y ejes del prototipo. Entradas: U0, N, D, T."""
    return """float s = U0.x;
return float3(sin(T * 0.21 + s * 40.0), sin(T * 0.17 + s * 70.0), cos(T * 0.19 + s * 55.0)) * 0.8 + N * D * 0.0004;"""


if __name__ == "__main__":  # para Tests/ver_cueva.cjs
    import json
    print(json.dumps({"fuerza": STRENGTH, "pieza": surface(), "sol": sun_mask(), "niebla": fog(), "cielo": ambient_sky(), "lago": lake(), "haces": beams(), "halo": halo(), "cascada": fall(), "llama": glow(), "motas": motes(), "vaiven": motes_offset()}))
