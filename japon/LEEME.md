# Japón al amanecer para Unreal (nivel nuevo, id `japon`)

**Nada de esto se ha compilado ni visto en Unreal.** Va después del puerto: cueva.patch, inicio.patch, puerto.patch, nombres-largos.patch y este. Entra limpio antes o después de `nombres-largos.patch`, y no toca lo de las medallas.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/japon.patch`.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz.
3. `python unir.py <proyecto>`: suma las mallas al manifest y los textos (es, en) a `textos.tsv`.
4. De `sonido/lugares/lugares.zip`: `S_Musica_japon`, `S_Meta_japon`, `S_Toc_1` a `3`, `S_Agua`, `S_PataGato`, `S_Carpa_1/2`. Compilar.
5. En el editor, en este orden: `py import_assets.py`, `py create_vals_materials.py` y `py import_audio.py` (3 materiales nuevos: cielo, lago y chorro).
6. `Tests\vigilar.ps1` y el guion `japon.txt` (41,7 s, sin caídas). Comparar fotos con `vistas/`.
7. Medallas: sumar esta fila a la tabla de `RCMedals`: `{"japon", 45, 54, 75},` (provisional, sale de los jugadores simulados).

## Qué cambia en el código
- `RCSim`: pieza nueva `Sway` (se mece a los dos lados de su sitio al compás). La usan las carpas de tela y servirá para China.
- **`RCSim`, fallo corregido:** si el ratón saltaba justo antes de que subiera la bandeja, la bandeja lo atravesaba. Ahora una pieza que sube más deprisa que él lo recoge. Pasa también en el prototipo. Afecta a cualquier pieza que suba; los guiones de cueva y puerto dan el mismo tiempo que antes.
- `RCVals`, `RCValsActor`, `RCEnvironment`: dibujo, luz y sonidos por datos. `LevelCount` 9 a 10, décimo en `Ids`.
- Catálogo de la interfaz: dificultad de Japón de 3 a 2, la que mide el robot.

## Qué mirar
- Borde de cada bandeja: ámbar quieta, crema al subir, azul a punto de caer. El brazo del gato debe llegar siempre a su cojín.
- El lago es translúcido solo para que la niebla no lo tiña. Si parpadea o tapa halos, es su orden de dibujo.
- Las copas de los árboles son mallas fijas (276 mil y 73 mil triángulos, con Nanite). Comprobar que Nanite no las adelgace de lejos.
- Luz sin recompilar: `-RCLight=jsol=5.6,jrelleno=3.02,jniebla=0.0617,jexpo=0.46`. Son estimaciones mías.
- Rendimiento sin medir: 440 mil triángulos fijos, 158 halos y 420 pétalos que se mueven en cada cuadro.

## Probado, fuera de Unreal
- Física C++ contra el prototipo: 172 partidas, 670.690 pasos. Sin el arreglo de la bandeja, **ninguna diverge**; con él divergen 2, que son las que el arreglo cambia a propósito.
- Robot: 60 de 60 llegan a la meta, 6 caídas en total, entre 39,6 y 58,8 s.
- Vigilante: 0 fallos en los 10 niveles (7 guiones, teclas al azar, 1 a 4 ratones) y en la Plaza.
- Interfaz con 11 lugares: 1.876 comprobaciones, 0 fallas.
- Movimientos de cañas, chorros, carpas, banderines, gato y pétalos contra el prototipo: 10.824 comprobaciones, diferencia máxima menor de 1 mm.
- `vistas/`: arriba el prototipo, abajo lo de esta entrega en WebGL. Diferencia media de 7 a 13 sobre 255. No prueba la luz de Unreal. Ahí faltan el quesito y la copa, que los pone el juego.
- `RCValsActor` y `RCEnvironment` pasan la sintaxis con cabeceras simuladas. `RCGameMode` y `RCLevelActor` no pasaron por ningún compilador, y los scripts de Python no se ejecutaron en el editor.

## Diferencias con el prototipo
- Los faroles de papel se ven algo menos amarillos y sus halos más suaves.
- La moneda del gato usa la letra Chango (licencia libre), la misma de la interfaz.
