"""Escribe letras_<idioma>.txt: el ancho de cada carácter que usa ese idioma, para ui_test. Uso: python letras.py <Content/UI> <salida>"""
import os
import sys

from fontTools.ttLib import TTFont

with open(os.path.join(sys.argv[1], "Textos", "textos.tsv"), encoding="utf-8") as f:
    table = [line.split("\t") for line in f.read().splitlines()]
rows = {row[0]: row for row in table}
for column in range(1, len(table[0]) - 1):
    used = {ord(c) for row in table[1:] for c in row[column]} | set(range(0x20, 0x180))
    out = []
    for index, key in enumerate(("LetraTitulo", "LetraNegrita", "LetraTexto")):
        font = TTFont(os.path.join(sys.argv[1], "Fonts", rows[key][column]))
        em, cmap, wide = font["head"].unitsPerEm, font.getBestCmap(), font["hmtx"]
        out.append(f"F {index} {font['hhea'].ascent / em:.3f} {-font['hhea'].descent / em:.3f}")
        out += [f"{c} {wide[cmap[c]][0] / em:.3f}" for c in sorted(used) if c in cmap]
    with open(os.path.join(sys.argv[2], f"letras_{table[0][column]}.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
