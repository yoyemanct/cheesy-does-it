# Taller del relojero para Unreal (nivel nuevo, id `relojero`)

**Nada de esto se ha compilado ni visto en Unreal.** Va **después de `plaza-entrega`**. El parche se ensayó en dos bases: vals + idiomas + plaza, y esa misma con `fisicas-2` y `raton-vivo` encima. Entra limpio en las dos.

## Qué trae
- `SourceAssets/`: 41 mallas y `manifest_taller.json`.
- `archivos/`: datos del nivel, pruebas y dos guiones (`relojero.txt` y un `cielo2.txt` de reemplazo; ver abajo).
- `parches/taller.patch`: `RCVals` y `RCValsActor` (engranajes, péndulos, agujas, parejas que bailan, polvo y luces), `RCEnvironment` (cuarto de noche), registro del nivel (`LevelCount` pasa de 6 a 7), 11 materiales `M_RC_Taller_*`, la cúpula `M_RC_Cielo_taller` y dos filas en `textos.tsv`.
- `codigo-con-taller/`: el módulo completo sobre idiomas + vals + plaza, **sin** `fisicas-2` ni `raton-vivo`. Es para comparar, no para copiar encima.

El núcleo de física no cambia: péndulos y carro usan piezas que ya existían.

## Pasos
1. `git apply --check parches/taller.patch`; si no avisa nada, `git apply parches/taller.patch`. Los dos avisos de "trailing whitespace" son normales.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz del proyecto.
3. `python unir_manifest.py <proyecto>`.
4. Compilar.
5. En el editor, **en este orden**: `py import_assets.py` y luego `py create_vals_materials.py`, porque tres materiales usan dibujos de las mallas. Debe terminar con "26 materiales listos".
6. `Tests\vigilar.ps1` y el guion `relojero.txt` (38,5 s, sin caídas). Comparar fotos con `vistas/`.

## Qué mirar
- La única sombra viene de un foco que sigue al ratón a 42 m. Si hay sombras cortadas en los bordes, es su cono.
- Las agujas van de las 11:45 a medianoche según el avance. Al llegar, la esfera se aviva y la campana se sacude.
- En los charcos de luz, haces y sombras pintadas: si alguno sale como un cuadrado opaco, le falta su material. El código esconde esa malla y deja un aviso.
- Luz sin recompilar: `-RCLight=trelleno=1,tniebla=0.085,texpo=0.53`. Son estimaciones mías. La niebla también está en `WORKSHOP_FOG` de `rc_vals_shaders.py`; hay que cambiar las dos.
- Rendimiento sin medir: la malla fija tiene 265 mil triángulos y 33 materiales, y hay 46 piezas móviles.

## Cambios a entregas anteriores
- **Niebla de cielo y Plaza.** Calculé mal la densidad: Unreal usa potencias de 2, no de e. El parche sube `vniebla` de 0,053 a 0,077 y `niebla` de la Plaza de 0,138 a 0,2. Si ya las ajustaron mirando Unreal, manda lo que se vea.
- **Guion `cielo2.txt`.** Con `fisicas-2`, el guion viejo se cae y el vigilante termina en "HAY FALLOS". La causa es el arreglo 2: al salir rodando de una placa del acordeón, el ratón conserva los 3,9 m/s de la placa. El guion nuevo (33,9 s) llega con y sin `fisicas-2`. Ojo: ese impulso cambia un poco cómo se siente el cielo 2; no medí si cambia la dificultad.

## Probado, fuera de Unreal
- Física C++ contra el prototipo: 88 partidas, 310.930 pasos, ninguna diverge, error máximo 3e-12 m. El robot llega 24 de 24 veces, sin caídas.
- Vigilante: 0 fallos en todos los niveles, con y sin `fisicas-2`.
- Movimientos contra el prototipo: 10.851 comprobaciones, diferencia máxima 5e-6.
- `vistas/`: arriba el prototipo, abajo las mallas, datos, luces, niebla y textos de material de esta entrega, dibujados en WebGL. Diferencia media de 10 a 14 de 255. No prueba la luz de Unreal. No incluye el polvo ni los quesitos.
- `RCValsActor.cpp` pasa la sintaxis con cabeceras simuladas, no con las de Unreal. `RCEnvironment.cpp`, `RCGameMode.cpp` y `RCLevelActor.cpp` no pasaron por ningún compilador, y los scripts de Python no se ejecutaron en el editor.

## Diferencias con el prototipo
- El brillo del metal usa un valor medio en vez del mapa de manchas, y el cuero no lleva relieve.
- Las luces pintadas son una aproximación: el navegador las suma al final y Unreal antes del tono.

## Pendiente de otros
- Música: el id del nivel es `relojero`, y el sonido entregado se llama `S_Musica_taller`. Hay que unirlos.
- Fotos del menú: `Foto_relojero` y `FotoS_relojero`.

Repetir las mallas: `herramientas/exportar/taller.cjs`.
