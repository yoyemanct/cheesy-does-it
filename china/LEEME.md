# China, el dragón de papel, para Unreal (nivel nuevo, id `china`)

**Nada de esto se ha compilado ni visto en Unreal.** Va después de Japón: cueva.patch, inicio.patch, puerto.patch, nombres-largos.patch, japon.patch y este. Necesita la pieza `Sway` que trae Japón.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/china.patch`.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz.
3. `python unir.py <proyecto>`: suma las mallas al manifest y los textos (es, en) a `textos.tsv`.
4. De `sonido/lugares/lugares.zip`: `S_Musica_china`, `S_Meta_china`, `S_Viento`, `S_Tambor_1/2` y `S_Papel_1` a `3`. Compilar.
5. En el editor, en este orden: `py import_assets.py`, `py create_vals_materials.py` y `py import_audio.py` (6 materiales nuevos: cielo, nubes, aleta, peñas, lomo y escamas).
6. `Tests\vigilar.ps1` y el guion `china.txt` (32,7 s, sin caídas). Comparar fotos con `vistas/`.
7. Medallas: sumar a la tabla de `RCMedals` la fila `{"china", 45, 54, 75},` (provisional: 45 s es la meta del nivel y el resto guarda la proporción de Japón).

## Qué cambia en el código
- `RCSim` no se toca. Faroles y dragón son `Sway`; el lomo son 56 choques de 0,85 m sin malla propia. En sus datos, `base` es la subida constante, que ya va en el choque: solo la usa la prueba.
- El cuerpo que se ve es una malla recta que dobla el material (`M_RC_Dragon_Lomo` y `M_RC_Dragon_Escamas`). `ARCVals` le pone `Fase` en cada cuadro con el reloj de la física. **Si cambia el dragón en `china_extra.json`, hay que repetir `create_vals_materials.py`**, porque la onda va escrita en el material.
- Sonidos al pisar, por datos: `"pisa":[desde,hasta]` son los móviles que suenan y `"repite"` cada cuántos compases mientras se siga encima. Los atiende `ARCVals::Follow`.
- `PaintMover` sale de lo que hacía Japón con los bordes de sus bandejas y ahora lo usan los dos.
- `LevelCount` 10 a 11, undécimo en `Ids`. En el catálogo de la interfaz, dificultad de 4 a 3, la que mide el robot.

## Qué mirar
- **Lomo y rueda juntos:** el queso debe apoyarse en el dibujo también donde más se dobla (avance 112 a 136). Si se separan, revisar `Fase`.
- El dibujo del lomo no debe parpadear ni desaparecer al mirar de lado (`SetBoundsScale` 1.3), y su sombra debe moverse con él. Lomo y escamas van sin Nanite.
- Borde de los faroles: ámbar si suben, azul si bajan.
- Peñas: su color viaja en UV1 y UV2. Si salen blancas, se perdieron al importar.
- `T_chEsc_BC`, `T_chLomo_BC`, `T_chPena_BC` y `T_chPena_N` deben existir en `/Game/Meshes` antes de crear los materiales.
- El mar de nubes es translúcido para que la niebla no lo tiña. Si tapa halos, es su orden de dibujo.
- Luz sin recompilar: `-RCLight=nsol=7.4,nrelleno=3.99,nniebla=0.0637,nexpo=0.46`. Son estimaciones mías. El relleno alto puede dar reflejos demasiado fuertes en lo dorado; si pasa, bajar `nrelleno`.
- Rendimiento sin medir: 510 mil triángulos fijos (392 mil son matas, con Nanite), 186 halos y 322 copias que se mueven en cada cuadro.

## Probado, fuera de Unreal
- Física C++ contra el prototipo: 132 partidas, 518.647 pasos, **ninguna diverge**.
- Robot: 60 de 60 llegan a la meta, 33 caídas en total, entre 32,6 y 84,2 s.
- Vigilante en China: 0 fallos (guion, teclas al azar, 1 a 4 ratones). Los otros niveles no se repitieron, porque la física es la misma de la entrega de Japón, que salió limpia en los 10 y en la Plaza.
- Aletas, luces, cabeza, perla, faroles del cielo y centro del lomo contra el prototipo: 50.556 comprobaciones, diferencia máxima menor de 0,1 mm. Regla de los sonidos al pisar: bien.
- Interfaz con 11 lugares: 1.882 comprobaciones, 0 fallas.
- `vistas/`: arriba el prototipo, abajo lo de esta entrega en WebGL, con los textos HLSL que doblan el cuerpo. Diferencia media de 7 a 11 sobre 255. No prueba la luz de Unreal. Ahí faltan el quesito y la copa, que los pone el juego.
- Ensayo del parche encima de Japón: limpio.
- `RCValsActor` y `RCEnvironment` pasan la sintaxis con cabeceras simuladas. `RCGameMode` y `RCLevelActor` no pasaron por ningún compilador, y los scripts de Python no se ejecutaron en el editor.

## Diferencias con el prototipo
- Los faroles se ven algo menos amarillos y sus halos más suaves.
