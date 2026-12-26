"""Pone los textos de «volver a jugar» en textos.tsv y quita los de las ruedas viejas. Se puede repetir. Uso: python unir.py <carpeta del proyecto>
En textos_idiomas.tsv, una celda vacía deja lo que ya hay en la tabla."""
import os
import sys

here = os.path.dirname(os.path.abspath(__file__))
path = os.path.join(sys.argv[1], "Content", "UI", "Textos", "textos.tsv")
with open(path, encoding="utf-8", newline="") as f:
    text = f.read()
end = "\r\n" if "\r\n" in text else "\n"
table = [line.split("\t") for line in text.rstrip("\r\n").split(end)]
with open(os.path.join(here, "textos_idiomas.tsv"), encoding="utf-8") as f:
    news = [line.split("\t") for line in f.read().splitlines() if line]
head, codes = table[0], news[0]
where = [head.index(code) for code in codes]
table = [row for row in table if row[0] not in ("UiWheel", "UiSpeed", "UiJump", "UiBalance")]
rows = {row[0]: row for row in table}
added = 0
for new in news[1:]:
    if new[0] not in rows:
        rows[new[0]] = [new[0], *[""] * (len(head) - 1)]
        table.append(rows[new[0]])
        added += 1
    for column, value in zip(where, new):
        if value:
            rows[new[0]][column] = value
with open(path, "w", encoding="utf-8", newline="") as f:
    f.write(end.join("\t".join(row) for row in table) + end)
print("textos nuevos:", added)
for column, code in zip(where[1:], codes[1:]):
    missing = [row[0] for row in table if not row[column]]
    print(code, "completo" if not missing else f"incompleto, no se ofrecerá: {missing}")
