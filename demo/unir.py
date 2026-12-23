"""Suma los textos de la demo (es, en) a textos.tsv. Se puede repetir. Uso: python unir.py <carpeta del proyecto>"""
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
path = os.path.join(sys.argv[1], "Content", "UI", "Textos", "textos.tsv")
with open(path, encoding="utf-8", newline="") as f:
    text = f.read()
text = text.replace("UiGrade3\tSemicurado\tMedium\t", "UiGrade3\tSemicurado\tSemi-aged\t")  # en inglés salía «Medium, medium»
end = "\r\n" if "\r\n" in text else "\n"
known = {line.split("\t")[0] for line in text.split(end)}
with open(os.path.join(here, "textos_demo.tsv"), encoding="utf-8") as f:
    rows = [line for line in f.read().splitlines() if line and line.split("\t")[0] not in known]
with open(path, "w", encoding="utf-8", newline="") as f:
    f.write(end.join([text.rstrip("\r\n"), *rows]) + end)
print("textos nuevos:", len(rows))
