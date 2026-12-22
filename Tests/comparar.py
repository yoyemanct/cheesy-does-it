"""Compara paso a paso los .csv de dos carpetas (todo menos el numero de cuadro). Uso: comparar.py <a> <b>"""
import glob, os, sys
def rows(p):
    with open(p, encoding="utf-8") as f: return [l.rstrip().split(",", 1)[1] for l in f]
bad = 0
for p in sorted(glob.glob(os.path.join(sys.argv[1], "*.csv"))):
    q = os.path.join(sys.argv[2], os.path.basename(p))
    if not os.path.exists(q): print("falta", q); bad += 1; continue
    a, b = rows(p), rows(q); d = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), None)
    ok = d is None and len(a) == len(b); bad += not ok
    if not ok:
        print("DISTINTO %s: %d y %d filas, primera diferencia en fila %s" % (os.path.basename(p), len(a), len(b), d))
        if d is not None: print("  ", a[d][:150]); print("  ", b[d][:150])
    else: print("igual %-26s %d pasos" % (os.path.basename(p), len(a) - 1))
print("diferencias:", bad); sys.exit(bad > 0)