# Plaza Mayor nueva para Unreal (anochecer, guitarra gigante, tarimas-pandereta)

**Nada de esto se ha compilado ni visto en Unreal.** Va **después de `vals-entrega`**, y entra igual con o sin la entrega de idiomas de la interfaz. Solo cambia el dibujo: `madrid.json`, choques, reglas y `RCSim` no se tocan.

## Qué trae
- `SourceAssets/`: 10 mallas y `manifest_plaza.json`. Reemplazan `SM_Madrid_Static`, `SM_Madrid_ArcoOff` y `SM_Madrid_ArcoOn`; 7 son nuevas.
- `archivos/`: `Content/Data/madrid_extra.json` y dos pruebas.
- `parches/plaza.patch`: `RCVals` (movimientos), `RCValsActor` (los dibuja), `RCLevelActor` (arcos), `RCEnvironment::ApplyMadrid` (luz), una línea en `DuelTick` y 5 materiales nuevos en `create_vals_materials.py`.
- `codigo-con-plaza/`: el módulo completo ya unido, sobre `interfaz/codigo-con-idiomas`, para comparar.

## Pasos
1. Con `vals-entrega` ya puesta: `git apply --check parches/plaza.patch`, y si no avisa nada, `git apply parches/plaza.patch`.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz del proyecto.
3. `python unir_manifest.py <proyecto>`.
4. Compilar.
5. En el editor: `py import_assets.py` y `py create_vals_materials.py`. El segundo debe terminar con "14 materiales listos".
6. Partida de 4 y foto. Comparar con `vistas/plaza.jpg`.

## Qué mirar
- Al ganar un punto el arco se apaga y las seis cuerdas vibran fuerte unos dos segundos.
- Cuerdas graves en el uno, medias en el dos y agudas en el tres; bombillas en tres grupos; el caballito da una vuelta cada cuatro compases.
- El haz es fuerte abajo y se borra arriba. Si sale al revés, en `beam()` cambiar `1.0 - UV.y` por `UV.y`.
- Si todo se ve negro o plano, falta `M_RC_Cielo_plaza`: esa cúpula da toda la luz de relleno. No debe verse en cámara.
- Luz sin recompilar: `-RCLight=sol=2.5,relleno=1,niebla=0.138,expo=0.46`. `expo` y `niebla` son estimaciones mías. **Los guiones de fotos viejos con `relleno=15` o `expo=0` queman esta versión.**
- Medir fps con 4 ratones: antes 96,8 (1 % peor 65,7). La malla fija tiene 100 mil triángulos y 31 materiales; si baja, lo primero es juntar materiales.

## Probado, fuera de Unreal
- Movimientos en C++ contra el prototipo: 1.692 comprobaciones, diferencia máxima 3e-9 (cuerdas con rasgueo, bombillas, notas, caballito).
- `vistas/plaza.jpg`: arriba el prototipo, abajo las mallas, datos y textos de material de esta entrega, dibujados en WebGL. Diferencia media 4,5 de 255. No prueba la luz de Unreal.
- Movimientos de París y cielo repetidos: siguen iguales.
- El parche entra limpio sobre `vals-entrega` y sobre el código con idiomas. `RCValsActor.cpp` pasa la sintaxis con cabeceras simuladas, no con las de Unreal. `RCEnvironment.cpp`, `RCLevelActor.cpp` y `RCGameMode.cpp` no pasaron por ningún compilador.
- El vigilante no se repitió: la física es la misma de `vals-entrega` (0 fallos en 180 partidas de la Plaza).

## Dudas
- `EmissiveStrength` en la tapa de la guitarra, igual que en las ventanas de París: si no existe, la tapa no late; lo demás sí.
- Sin sonido nuevo del rasgueo aquí. El momento es `ARCLevelActor::ArchStrums()`.
- `M_RCBeam` ya no se usa en la Plaza. No lo borré.

Repetir las mallas: `herramientas/exportar/madrid2.cjs`.
