# La cueva de quesos para Unreal (nivel nuevo, id `cueva`)

**Nada de esto se ha compilado ni visto en Unreal.** Va después del taller, la carrera completa y gráficos, y antes que el puerto. El parche entra limpio en esa base (con el sonido por lugar que ya está en `main`). Sobre `main` 9b56160 solo NO entra: necesita antes plaza, taller y carrera.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/cueva.patch` y después `patch -p1 -l < parches/inicio.patch`.
2. Copiar `SourceAssets/*` a `SourceAssets/` (incluye `Textures/`) y `archivos/*` a la raíz.
3. `python unir.py <proyecto>`: suma las mallas al manifest y 7 textos (es, en) a `textos.tsv`. No copia la tabla entera.
4. De `sonido/lugares/lugares.zip`, los WAV de la cueva a donde están los demás: `S_Musica_cueva`, `S_Meta_cueva`, `S_Leccion`, `S_Puerta_Sube/Baja`, `S_Montacargas_Sube/Baja`, `S_Gota_1` a `3`, `S_Cascada`.
5. Compilar.
6. En el editor, en este orden: `py import_assets.py`, `py create_cave_materials.py`, `py import_audio.py`.
7. `Tests\vigilar.ps1` y el guion `cueva.txt` (42,22 s, sin caídas). Comparar fotos con `vistas/`.

## Lo primero que hay que mirar
- **Las mallas `SM_Cueva_*` llevan 4 juegos de UV** y ahí va toda la luz. Si el importador de glTF pierde alguno, la cueva sale plana o con colores raros. `create_cave_materials.py` lo cuenta y avisa al empezar: si avisa, parar ahí.
- La niebla es un efecto de pantalla antes del desenfoque. Con `r.SeparateTranslucency=0` (calidad baja) podría tapar halos, haces y llamas. Mirarlo en la calidad más baja.
- El lago es translúcido con orden -10. Si parpadea o tapa la barca, es eso.
- Luz sin recompilar: `-RCLight=csol=…,crelleno=…,cexpo=…,cvela=…`. Los valores de partida son estimaciones.
- Rendimiento sin medir. En la cueva Lumen (luz indirecta y reflejos) queda apagado a propósito, porque la luz ya viene calculada en las mallas. Comprobar que al salir a otro lugar vuelve (`LeaveCave`).

## Qué cambia en el código
- `RCSim`: pieza nueva `Glide` (ida y vuelta con esperas). Son la puerta y el montacargas, con el reloj de la simulación. El puerto usa la misma pieza.
- `RCWatch`: perdona hasta dos pasos seguidos con 10 cm o menos dentro de un sólido, solo a un ratón que ya cae.
- `RCVals`, `RCValsActor`, `RCEnvironment`: dibujo, luz, barca, velas y sonidos. Las 151 velas se resumen en una sola luz que sigue al ratón.
- Sonidos por datos: `"sonidos"` en `cueva_extra.json` (nombre, volumen, sitio, compás en que suena). Otros lugares pueden usarlo sin tocar código. `import_audio.py` pone en bucle los ambientes.
- Lecciones: `RCValsActor::LessonAt` lee `"lecciones"` y la interfaz muestra 7 avisos en `DrawTip`, con la tecla o el botón que se use. Salen aunque ya se haya terminado otro lugar; respetan el ajuste de avisos. El aviso de "te estás cayendo" tiene prioridad.
- `inicio.patch` (solo interfaz, 3 archivos): quien nunca terminó un lugar ve «Empieza por La cueva» y, al pulsar «Jugar», va derecho a ella sin pasar por la lista. Al terminarla, «Siguiente lugar» es París. Quien ya terminó algo sigue donde estaba. París sigue cargado detrás del menú; si alguien sale de la cueva sin terminarla, detrás queda la cueva, como con cualquier otro lugar. La cueva ya era la primera de la lista.
- `RCGameMode`: `LevelCount` 7 a 8, `cueva` va octava en `Ids`. El catálogo, las fotos y las etiquetas de la interfaz ya la tenían.

## Probado, fuera de Unreal
- Física C++ contra el prototipo: las 60 partidas del robot salen idénticas, incluida la de referencia en 42,22 s. Las 60 llegan sin caerse, entre 38,5 y 54 s.
- De 88 partidas con teclas al azar, 16 se separan del prototipo. Las que revisé apuntan a la zona de la puerta y el montacargas, donde el juego ya trata los techos de otra forma. No comprobé la causa una por una.
- Vigilante: 0 fallos en los 8 niveles, la cueva con 1 a 4 ratones y 216 minutos al azar.
- El guion lleva el giro con cuatro decimales: redondeado a dos, la vuelta daba 42,70 s.
- Puerta y montacargas suenan una vez por vuelta y en su momento, de 24 a 237 cuadros por segundo. La barca coincide con el prototipo.
- Interfaz: 1.848 comprobaciones sin fallas, con las 7 lecciones en teclado y mando y el inicio por la cueva, en español, inglés y textos largos (`Tests/ui_test_cueva.cpp`, que es el `ui_test.cpp` de `carrera-2` más las lecciones).
- `vistas/cueva-N.jpg`: arriba el prototipo, abajo lo de esta entrega en WebGL. Diferencia media de 4 a 10 sobre 255. No prueba la luz de Unreal.
- `RCValsActor`, `RCAudioSubsystem` y `RCEnvironment` pasan la sintaxis con cabeceras simuladas. **`RCGameMode`, `RCLevelActor` y `SRCRoot` no pasaron por ningún compilador**, y los scripts de Python no se ejecutaron en el editor.

## Pendiente o por decidir
- `RCMedals` solo tiene tiempos para París: la cueva sale sin medallas. El prototipo propone 52 s para la suya.
- El prototipo la llama "La catedral de queso"; aquí quedó "La cueva".
- Los sonidos no los ha oído nadie dentro del juego.

Repetir las mallas: `herramientas/exportar/cueva.cjs`.
