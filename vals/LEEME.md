# París mejorado y vals del cielo para Unreal

**Nada de esto se ha compilado ni visto en Unreal.** Las carpetas siguen las del proyecto. Los parches salen de `unreal/actual/` (copia del 22-dic por la tarde): faltan los cambios que el PC hizo después.

## Qué trae
- `parches/nucleo.patch`: RCSim. Móviles nuevos `Sink` (disco que se hunde) y `Bellows` (placa de fuelle). Reemplaza a `paris2-arte/codigo/sink.patch`: no aplicar los dos.
- `parches/juego.patch`: lector de niveles, ambiente, modo de juego y cámara.
- `RCCore/RCVals`: movimientos de adorno en C++ puro. `RCGame/RCValsActor`: el actor que los dibuja. `FRCSinkDisc` es la única clase para sombrillas, teclas y botones.
- `Content/Data`: 4 niveles y sus 4 archivos `_extra.json`. `SourceAssets`: 38 mallas y `manifest_vals.json`.
- `Content/Python/create_vals_materials.py`: crea 9 materiales (luz, halo, bruma, 3 cielos, 3 mares de nubes).

## Pasos
1. Confirmar todo en Git. Copiar `Source`, `Content`, `SourceAssets` y `Tests` encima del proyecto. **Ojo:** `Tests/gen_trace.cjs`, `export_level.cjs` y `parity.cpp` ya existen; si cambiaron en el PC, unir a mano.
2. `git apply --3way parches/nucleo.patch` y luego `juego.patch`. Donde choque, aplicar a mano:
   - `Sink` y `Bellows` van **antes de `Pulley`** en el enum: RCSim y RCScript usan `Kind >= EMover::Pulley` para lo que mueve StepReactive.
   - Se mueven dentro de `MoveWorld`, así que heredan el arreglo aa1a725 (una vez por paso del mundo, no por ratón).
   - Tras `LevelActor->Load(id)`: `Vals->Load(id, *LevelActor)`. Tras cada `Environment->Apply(...)`: `Environment->ApplySky(Vals->SkyName())`.
   - Al final del Tick: `Vals->Update(Sim->T, Pawn->EyeLocation())`. Tiene que ser `Sim->T` (con varios ratones, el del mundo), no `Clock`.
   - `LevelCount` pasa de 3 a 6. Si el menú nuevo tiene sus propias listas o miniaturas, añadir ahí cielo1, cielo2 y cielo3.
3. Compilar. `RCLight` solo existía fuera de Shipping y `Apply` lo usa siempre: el paquete Shipping no debería compilar sin el `#else` del parche.
4. `python unir_manifest.py <proyecto>`. En el editor: `py import_assets.py` y después `py create_vals_materials.py`. Ambos dicen al final si hubo errores.
5. El segundo script escribe los parámetros de un material de fachada. Si no aparece `EmissiveStrength`, cambiar `WindowName` en `RCValsActor.cpp`; sin eso las ventanas no laten, lo demás sí.
6. Comprobar que `/Game/Materials` entra en el paquete: se carga por ruta, igual que `/Game/Meshes`.

## Pruebas en Unreal, en este orden
1. `-RCScript=Tests/guiones/cielo1.txt` (y 2 y 3). Fuera de Unreal: meta en 27,50 / 33,67 / 41,46 s, sin caídas. Repetir los guiones de París: normal 64 a 69 s, atajo 57 a 61 s.
2. Mirar una sombrilla, una tecla y un botón: el borde se pone azul 0,6 compases antes de hundirse y vuelve a cálido al subir.
3. Comparar con `vistas/` (arriba el prototipo, abajo nuestro material) y con las fotos de `escenarios/`. Luz sin recompilar: `-RCLight=vsol=2.8,vrelleno=1.5,vniebla=0.053,vexpo=0.27`. `vrelleno` y `vexpo` son estimaciones mías.
4. Medir fps en París con y sin bruma (`ShowFlag.Translucency 0`; también apaga los halos). Si pesa, quitar una capa de `bruma` en `paris_extra.json`.

## Comprobado fuera de Unreal
| Qué | Resultado |
|---|---|
| Física del cielo, prototipo contra C++ | 964 partidas, 3,63 millones de pasos, 0 divergencias |
| Física de nubes, cocina y París con este núcleo | 608 partidas, 2,96 millones de pasos, 0 divergencias |
| Robot en el cielo | 177 de 180 a la meta |
| Robot 47 de 48 | el que falla es del nivel de nubes, no de París |
| Acordeones, metrónomos, sombrillas, telas, notas | diferencia menor que 1e-13 m; telas solo en reposo, notas sin su desvío al azar |
| Cielos, nubes y bruma en WebGL | diferencia media de 0,28 sobre 255 o menos |
| `RCValsActor.cpp` | sin errores de sintaxis contra cabeceras simuladas, no las de Unreal |
| HLSL | glslang lo acepta con el struct fuera de la función y sin optimizar; falta el compilador de Unreal |

La paridad se midió **sin** el arreglo aa1a725; hay que repetirla sobre el núcleo del PC.

## Dudas y límites
- Un solo cielo por nivel, centrado en una cámara. En pantalla dividida las otras vistas verían el mar de nubes descentrado si los ratones se alejan mucho.
- La bruma se funde con el cielo del prototipo; el de París en Unreal es otro, y puede notarse en el horizonte.
- El cielo no tiene música asignada (`S_Musica_cielo1` a `3`).
- No llevé el humo de chimeneas ni el reflejo del agua de París.

## Repetir las pruebas (Linux)
`run_cielo.sh <escenarios/cielo> <three.cjs>` · `EXPORTAR=<herramientas/exportar> node ver_cielo.cjs <escenarios> <three> <salida>`, luego `vals.cjs` y `vals.cpp` · `guiones_cielo.cjs` y `guion.cpp`. Mallas: `herramientas/exportar/cielo.cjs`.
