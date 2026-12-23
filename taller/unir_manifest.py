"""Suma SourceAssets/manifest_taller.json a SourceAssets/manifest.json sin tocar lo demás. Uso: python unir_manifest.py <carpeta del proyecto>"""
import json
import os
import sys

src = os.path.join(sys.argv[1], "SourceAssets")
with open(os.path.join(src, "manifest_taller.json"), encoding="utf-8") as f:
    new = {a["name"]: a for a in json.load(f)["assets"]}
path = os.path.join(src, "manifest.json")
with open(path, encoding="utf-8") as f:
    doc = json.load(f)
kept = [a for a in doc["assets"] if a["name"] not in new]
print("cambian:", ", ".join(sorted(a["name"] for a in doc["assets"] if a["name"] in new)) or "ninguna")
print("nuevas:", len(new) - (len(doc["assets"]) - len(kept)))
doc["assets"] = kept + list(new.values())
with open(path, "w", encoding="utf-8") as f:
    json.dump(doc, f, indent=1, ensure_ascii=False)
