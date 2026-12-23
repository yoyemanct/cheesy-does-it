# El puerto de los cerros para Unreal (nivel nuevo, id `puerto`)

**Nada de esto se ha compilado ni visto en Unreal.** Va justo después de la cueva (`cueva.patch` e `inicio.patch`). Este parche está rehecho encima de ella: el anterior ya no sirve. La pieza `Glide`, el cambio de `RCWatch` y los sonidos por datos vienen con la cueva.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/puerto.patch`.
   Después, `interfaz/puerto`: `patch -p1 -l < nombres-largos.patch` y copiar su `Content/UI` (postal y etiquetas). Entra limpio.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz.
3. `python unir.py <proyecto>`: suma las mallas al manifest y los textos (es, en) a `textos.tsv`.
4. De `sonido/lugares/lugares.zip`, los WAV del puerto: `S_Musica_puerto`, `S_Meta_puerto`, `S_Toldo_Abre_1/2`, `S_Toldo_Recoge_1/2`, `S_Funicular_Arranca/Llega`, `S_Bocina`, `S_Gaviota_1` a `3`, `S_Olas`. Compilar.
5. En el editor, en este orden: `py import_assets.py` y `py create_vals_materials.py` y `py import_audio.py` (4 materiales nuevos: cielo, mar, haz y bandera).
6. `Tests\vigilar.ps1` y el guion `puerto.txt` (45,6 s, sin caídas). Comparar fotos con `vistas/`.

## Dos avisos sobre entregas anteriores
- `unir.py` repone `LevelClock` y `LevelClockHint` solo si faltan; la tabla de `carrera-2` ya los trae.
- **París: la ropa tendida perdía su luz a contraluz** al exportar. Aquí va `SM_Paris_Static.glb` corregido (misma forma, solo cambia el color propio de 8 telas). Reemplaza al de `vals-entrega`, y usa los mismos nombres de material que el puerto.

## Qué cambia en el código
- `RCVals`, `RCValsActor`, `RCEnvironment`: dibujo, luz y sonidos (`"sonidos"` en `puerto_extra.json`; los que no llevan sitio se oyen igual en todo el lugar). `LevelCount` 8 a 9 en `RCGameMode`, noveno en `Ids`, y en el catálogo de la interfaz, detrás de Japón, dificultad 2 (la medida por el robot).

## Qué mirar
- El borde de cada toldo debe ir siempre con su choque: ámbar quieto, azul a punto de irse, blanco recién abierto. Lo mismo en el funicular, en ámbar y azul.
- El haz del faro mira al jugador justo cuando se abre el primer toldo.
- El mar es translúcido solo para que la niebla no lo tiña. Si parpadea o tapa halos, es su orden de dibujo (`SetTranslucentSortPriority(-10)`).
- Luz sin recompilar: `-RCLight=psol=7,prelleno=3.75,pniebla=0.0164,pexpo=0.53`. Son estimaciones mías.
- Rendimiento sin medir. Lo más pesado: 192 mil triángulos fijos, 1.098 halos y 1.040 bocanadas de humo que se mueven en cada cuadro. Si falta velocidad, bajar primero `HarborPuffs` (8).

## Probado, fuera de Unreal
- Física C++ contra el prototipo: 124 partidas, 552.010 pasos. **Una diverge**: un ratón que ya caía al vacío, bajo el carro del funicular, donde el juego y el prototipo tienen reglas distintas para el techo. No cambia ninguna partida.
- Robot: 60 de 60 llegan a la meta (62 caídas en total, entre todos los perfiles).
- Vigilante, repetido con cueva, inicio y puerto puestos: 0 fallos en los 9 niveles (6 guiones, teclas al azar, 1 a 4 ratones) y en la Plaza. El guion del puerto llega en 45,6 s y el de la cueva en 42,22 s, sin caídas.
- Los avisos de toldos y funicular caen en el momento en que la pieza arranca o se detiene (140 comprobaciones de los datos).
- Interfaz con 11 lugares y `nombres-largos.patch`: 1.870 comprobaciones, 0 fallas.
- Movimientos de barcos, toldos, gaviotas, ruedas, gato y faro contra el prototipo: 9.394 comprobaciones, diferencia máxima 2 cm (gaviotas). Hecho con el parche anterior; esas funciones no cambiaron.
- `vistas/`: arriba el prototipo, abajo lo de esta entrega en WebGL. Diferencia media de 9 a 18 sobre 255. No prueba la luz de Unreal.
- `RCValsActor` y `RCEnvironment` pasan la sintaxis con cabeceras simuladas. `RCGameMode` y `RCLevelActor` no pasaron por ningún compilador, y los scripts de Python no se ejecutaron en el editor.

## Diferencias con el prototipo
- Los halos y el destello del faro se ven algo más anchos y suaves; el humo, algo más ligero.
- Los reflejos en chapas y metales pueden salir algo más brillantes.

## Pendiente de otros
- Los sonidos no los ha oído nadie dentro del juego.
- El puerto sale sin medallas: `RCMedals` solo tiene París.

Repetir las mallas: `herramientas/exportar/puerto.cjs`.
