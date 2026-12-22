"""Resume los .csv de un guion. Uso: medir.py <carpeta> [--detalle filtro]"""
import csv, glob, os, sys
def load(p):
    with open(p, encoding="utf-8") as f: return list(csv.DictReader(f))
def ev(rows):
    return [(i, *e.split(":")) for i, r in enumerate(rows) for e in r["eventos"].split()]
def main():
    d, detail = sys.argv[1], sys.argv[3] if len(sys.argv) > 3 else None
    for p in sorted(glob.glob(os.path.join(d, "*.csv"))):
        n = os.path.basename(p)[:-4]; R = load(p); E = ev(R); f = lambda i, k: float(R[i][k])
        if detail:
            if detail in n:
                print(n)
                for i, k, v in E:
                    if k not in ("quesito", "carga"): print("  t=%6.2f %-9s %5s  x=%6.2f y=%5.2f z=%7.2f v=%5.2f incl=%5.2f" % (f(i, "t"), k, v[:5], f(i, "x"), f(i, "y"), f(i, "z"), f(i, "v"), f(i, "inclinacion")))
            continue
        out = ["max_v=%.2f" % max(float(r["v"]) for r in R), "max_incl=%.2f" % max(abs(float(r["inclinacion"])) for r in R)]
        for j, (i, k, v) in enumerate(E):
            if k == "salto" and not n.startswith("5"):
                end = next((a for a, b, _ in E[j + 1:] if b == "aterriza"), None); last = end or len(R) - 1
                y0, x0, z0 = f(i - 1, "y"), f(i - 1, "x"), f(i - 1, "z")
                out.append("salto carga=%s sube=%.2f m alcance=%.2f m aire=%.2f s%s" % (v[:4], max(f(q, "y") for q in range(i, last + 1)) - y0, ((f(last, "x") - x0) ** 2 + (f(last, "z") - z0) ** 2) ** .5, f(last, "t") - f(i - 1, "t"), "" if end else " SIN ATERRIZAR"))
        c = {}
        for _, k, _v in E: c[k] = c.get(k, 0) + 1
        print("%-20s t=%.2f caidas=%s %s | %s" % (n, f(-1, "t"), R[-1]["caidas"], "; ".join(out), " ".join("%s=%d" % x for x in c.items())))
main()