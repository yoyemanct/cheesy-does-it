"""Corrige 24 textos (es, en) y suma los de créditos y mando perdido a textos.tsv. Se puede repetir.
Uso: python unir.py <carpeta del proyecto>"""
import os
import sys

CHANGES = {  # clave: (español, inglés); None = queda igual
    'UiFriendsHint':(None,'2 to 4 players on one screen'),
    'UiGarage':(None,'Customize'),
    'UiLevel1':(None,'beginner'),
    'UiLastCheck':('Volver al último punto de control',None),
    'UiCtlRetry':('Volver al punto de control',None),
    'UiMissingFor':(None,'You missed {1} by {0} s.'),
    'UiAllMedals':(None,"You've got the gold. Cheese doesn't get any finer."),
    'UiApplyHint':(None,'Changes on this tab take effect when you apply them'),
    'UiModeHint':(None,"Relaxed helps you keep your balance. In Realistic, it's all up to you"),
    'UiReal':(None,'Realistic'),
    'UiBalanceReal':(None,'Mode: Realistic'),
    'UiMeterHint':(None,'When to show it beside your mouse'),
    'UiFriendsRules':('Plaza Mayor, Madrid. Siempre hay un arco menos que ratones. Gana quien llega a {0} puntos.',"Plaza Mayor, Madrid. There's always one arch too few. First to {0} points wins."),
    'UiReady':('Entrar / Listo','Join / Ready'),
    'UiPlazaHint':(None,'Dash through the arches'),
    'UiRaceRules':(None,'Everyone on the same track, shoving allowed. First to finish wins; the rest get {0} more seconds.'),
    'UiLiftText':('Reapareces un punto de control más adelante','You respawn one checkpoint ahead'),
    'UiFirstHome':(None,'{0} has finished!'),
    'UiPuertoText':(None,'Awnings that open in the lighthouse beam, and a funicular ride at sunset.'),
    'UiThanksText':(None,"That's the end of the demo. In the full game, Crumb's journey continues through these places."),
    'UiLessonCharge':(None,'Hold, then release: the longer you hold, the farther you jump'),
    'UiLessonAll':(None,'Last one! Build up speed and jump far'),
    'WheelCapHint':(None,'Fast and twitchy'),
    'LevelParis':(None,'Over the Rooftops of Paris'),
}

here = os.path.dirname(os.path.abspath(__file__))
path = os.path.join(sys.argv[1], "Content", "UI", "Textos", "textos.tsv")
with open(path, encoding="utf-8", newline="") as f:
    text = f.read()
end = "\r\n" if "\r\n" in text else "\n"
lines = [line for line in text.rstrip("\r\n").split(end) if not line.startswith("UiNoBest\t")]  # ya no se usa
known = set()
for i, line in enumerate(lines):
    cells = line.split("\t")
    known.add(cells[0])
    for k, new in enumerate(CHANGES.get(cells[0], ())):
        if new:
            cells[k + 1] = new
    lines[i] = "\t".join(cells)
with open(os.path.join(here, "textos_pulido.tsv"), encoding="utf-8") as f:
    rows = [row for row in f.read().splitlines() if row and row.split("\t")[0] not in known]
with open(path, "w", encoding="utf-8", newline="") as f:
    f.write(end.join([*lines, *rows]) + end)
missing = sorted(set(CHANGES) - known)
print("textos nuevos:", len(rows), "| corregidos que no están en la tabla:", missing or "ninguno")
