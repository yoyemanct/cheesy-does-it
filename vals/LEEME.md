# París mejorado y vals del cielo para Unreal

**Nada de esto se ha compilado ni visto en Unreal.** Base: aa1a725 **más la interfaz** (`interfaz/codigo-con-interfaz`). Va después de la interfaz; sin ella, dos bloques de RCGameMode no entran.

## Qué trae
- `parches/nucleo.patch` (RCSim: móviles `Sink` y `Bellows`), `juego.patch` (nivel, ambiente, modo de juego, cámara) y `pruebas.patch` (vigilante, simulador y niveles nuevos).
- Archivos nuevos en `Source`, `Content`, `SourceAssets` y `Tests`. `RCCore/RCVals` calcula los adornos; `RCGame/RCValsActor` los dibuja. `FRCSinkDisc` es la única clase para sombrillas, teclas y botones.
- `codigo-con-vals/`: el código completo ya unido, para comparar.
- 38 mallas y `manifest_vals.json`. `create_vals_materials.py` crea 9 materiales.

## Pasos
1. Confirmar todo en Git, con la interfaz ya dentro. Copiar encima `Source`, `Content`, `SourceAssets` y `Tests`: solo pisa `paris.json` y `paris_extra.json`.
2. En la raíz del proyecto: `git apply --ignore-whitespace parches/nucleo.patch`, luego `juego.patch` y `pruebas.patch`. Ensayado aquí: entran sin ajustes.
3. Compilar.
4. `python unir_manifest.py <proyecto>`. En el editor: `py import_assets.py` y después `py create_vals_materials.py`. Ambos dicen al final si hubo errores.
5. El segundo script escribe los parámetros de un material de fachada. Si no aparece `EmissiveStrength`, cambiar `WindowName` en `RCValsActor.cpp`; sin eso las ventanas no laten, lo demás sí.
6. Comprobar que `/Game/Materials` entra en el paquete.
7. `Tests/vigilar.ps1`: debe decir TODO BIEN.

## Si algo choca al unir
- `Sink` y `Bellows` van **antes de `Pulley`** en el enum: hay comparaciones `Kind >= EMover::Pulley`.
- En RCGameMode mis líneas llevan `[vals]`. `Vals->Load` va tras cada `LevelActor->Load` (también en la Plaza, para quitar lo del nivel anterior); `ApplySky` tras cada `Environment->Apply` de nivel; `Vals->Update` al final del Tick, después de la cámara, con `Sim->T` y no con `Clock`.
- París usa el mismo `paris_extra.json` que `DressParis`, ampliado. Agua, humo y halos los sigue dibujando `DressParis`; RCValsActor no los repite.

## Pruebas en Unreal, en este orden
1. `-RCScript=Tests/guiones/cielo1.txt` (y 2 y 3). Fuera de Unreal: meta en 27,50 / 33,67 / 41,46 s, sin caídas. Repetir los guiones de París: normal 65,0 a 68,2 s, atajo 56,7 a 59,8 s.
2. Mirar una sombrilla, una tecla y un botón: el borde se pone azul 0,6 compases antes de hundirse y vuelve a cálido al subir.
3. Comparar con `vistas/` (arriba el prototipo, abajo nuestro material) y con las fotos de `escenarios/`. Luz sin recompilar: `-RCLight=vsol=2.8,vrelleno=1.5,vniebla=0.053,vexpo=0.53`. `vrelleno` y `vexpo` son estimaciones mías.
4. Medir fps en París con y sin bruma (`ShowFlag.Translucency 0`; también apaga los halos). Si pesa, quitar una capa de `bruma` en `paris_extra.json`.

## Comprobado fuera de Unreal, sobre este mismo núcleo
| Qué | Resultado |
|---|---|
| Vigilante: 32 rutas, 1.008 min al azar en los 6 niveles, París y cielo 1 a 3 con 1 a 4 ratones, 180 partidas en la Plaza | 0 fallos |
| Rutas de París (8) y del cielo (3) | todas llegan, sin caídas |
| Contra el prototipo, 1.572 partidas y 6,6 millones de pasos | 94 partidas se separan, por los dos arreglos de abajo; quitándolos, 0 |
| Acordeones, metrónomos, sombrillas, telas, notas | diferencia menor que 1e-13 m |
| Cielos, nubes y bruma en WebGL | diferencia media de 0,28 sobre 255 o menos |
| `RCValsActor.cpp` | sin errores contra cabeceras simuladas, no las de Unreal. El resto de RCGame no se revisó así |

Los dos arreglos que el prototipo no tiene:
1. Topar con la cabeza en techos bajos (aa1a725).
2. **Nuevo, en `Sim::Walls`:** los discos que se hunden empujan antes que lo fijo. Sin esto, una sombrilla podía meter al ratón 16 cm en un tejado durante un paso (1 vez en 216 min al azar). Solo cambia niveles con discos.

En el cielo las rutas son teclas grabadas: con varios ratones el primero la recorre y los demás juegan al azar. Que el primero llegue siempre igual muestra que los otros no le mueven las piezas.

## Dudas y límites
- Un solo cielo por nivel, centrado en una cámara. En pantalla dividida las otras vistas verían el mar de nubes descentrado si los ratones se alejan mucho.
- La bruma se funde con el cielo del prototipo; el de París en Unreal es otro, y puede notarse en el horizonte.
- La música del cielo viene en `sonido/lugares/`; aquí no se conecta.
- En el menú, los tres recorridos salen con el mismo nombre y dificultad 5: el catálogo de RCUI solo conoce «cielo». Lo ajusta el hilo de la interfaz (dificultad real 3, 4 y 5).
- Medallas de París: 60, 72 y 90 s siguen sirviendo como primera medida; el camino es el mismo.

## Repetir las pruebas (Linux)
`run_cielo.sh <escenarios/cielo> <three.cjs>` · `EXPORTAR=<herramientas/exportar> node ver_cielo.cjs <escenarios> <three> <salida>`, luego `vals.cjs` y `vals.cpp` · `guiones_cielo.cjs` y `simular.cpp`. Mallas: `herramientas/exportar/cielo.cjs`.
