"""Suma las mallas de la cocina de la abuela al manifest.json y sus textos a textos.tsv, quita las dos filas de la cocina vieja y no toca lo demás. Se puede repetir. Uso: python unir.py <carpeta del proyecto>"""
import json
import os
import sys

here, project = os.path.dirname(os.path.abspath(__file__)), sys.argv[1]

source = os.path.join(project, "SourceAssets")
with open(os.path.join(source, "manifest_abuela.json"), encoding="utf-8") as f:
    new = {a["name"]: a for a in json.load(f)["assets"]}
path = os.path.join(source, "manifest.json")
with open(path, encoding="utf-8") as f:
    doc = json.load(f)
kept = [a for a in doc["assets"] if a["name"] not in new]
print("mallas que cambian:", ", ".join(sorted(a["name"] for a in doc["assets"] if a["name"] in new)) or "ninguna")
doc["assets"] = kept + list(new.values())
with open(path, "w", encoding="utf-8") as f:
    json.dump(doc, f, indent=1, ensure_ascii=False)

path = os.path.join(project, "Content", "UI", "Textos", "textos.tsv")
with open(path, encoding="utf-8", newline="") as f:
    text = f.read()
end = "\r\n" if "\r\n" in text else "\n"
# la cocina vieja sale del catálogo: sus dos filas de la interfaz ya no las usa nadie
text = end.join(line for line in text.split(end) if line.split("\t")[0] not in ("UiCocinaName", "UiCocinaText"))
known = {line.split("\t")[0] for line in text.split(end)}
with open(os.path.join(here, "textos_abuela.tsv"), encoding="utf-8") as f:
    rows = [line for line in f.read().splitlines() if line and line.split("\t")[0] not in known]
with open(path, "w", encoding="utf-8", newline="") as f:
    f.write(end.join([text.rstrip("\r\n"), *rows]) + end)
print("textos nuevos:", len(rows))
