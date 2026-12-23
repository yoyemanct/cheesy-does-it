# La cocina de la abuela, para Unreal (nivel nuevo, id `abuela`)

**Nada de esto se ha compilado ni visto en Unreal.** Va encima de `china.patch`. Es el último lugar del prototipo.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/abuela.patch`.
2. Copiar `SourceAssets/*` a `SourceAssets/` y `archivos/*` a la raíz (datos, pruebas y arte del menú).
3. `python unir.py <proyecto>`: suma las mallas al manifest y los textos (es, en) a `textos.tsv`, y quita de ahí `UiCocinaName` y `UiCocinaText`, que ya no usa nadie.
4. De `sonido/lugares/lugares.zip`: `S_Musica_abuela`, `S_Meta_abuela`, `S_Tapa_1` a `3`, `S_Tostador`, `S_Fosforos_Va`, `S_Fosforos_Vuelve`, `S_Tecla_1` a `4`, `S_Lluvia` y `S_Tetera`. Compilar.
5. En el editor, en este orden: `py import_assets.py`, `py create_vals_materials.py` (3 materiales nuevos: cielo, lluvia y vidrio) y `py import_audio.py`. Importar también las imágenes `abuela` del menú, como las del puerto.
6. `Tests\vigilar.ps1` en **todos** los niveles (cambia `RCSim`) y el guion `abuela.txt` (45,6 s, sin caídas). Comparar fotos con `vistas/`.
7. Medallas: sumar a la tabla de `RCMedals` la fila `{"abuela", 58, 70, 97},` (provisional: 58 s es la meta del nivel y el resto guarda la proporción de Japón).

## La cocina vieja
En el catálogo de la interfaz, `abuela` ocupa el lugar de `cocina`: ya no sale en el menú. En la lista de niveles, `LevelShown` ya la escondía y sigue igual: solo aparece con `-RCTodos` en versiones de desarrollo, nunca en la final. No se borró nada suyo.

## Qué cambia en el código
- **`RCSim`, `Sim::Duck`** (evita quedar 9 cm dentro de un sólido al caer entre la caja de fósforos y la lata de manjar): actúa también con piezas que van de lado, su margen pasa de .25 a .3, la velocidad de subida queda limitada a 0 o a la de la pieza, y se repite después de `Walls()`. En los demás niveles las partidas de comparación dan lo mismo que antes.
- **Audio:** `SetAmbient` tiene ahora dos lugares para sonidos continuos (lluvia y tetera). Con uno solo, se habrían cortado uno al otro en cada cuadro. `HushAmbient` calla los dos.
- `ARCVals`: humo y halos que viajan con las piezas salen de lo que hacía el puerto y ahora los usan los dos. **Mirar que el puerto siga igual.** Aviso rojo del pan, azul de la tecla y aguja de la radio salen de `rc::EdgeWarns` y `rc::RadioNeedle`.
- `rc_vals_shaders.py`: el cuarto del taller y el de la cocina comparten una función; el texto del taller queda idéntico.
- `LevelCount` 11 a 12, duodécimo en `Ids`.

## Qué mirar
- Ventanas: lluvia y ciudad detrás del vidrio, sin parpadeo. Descuentan la niebla: si cambia `aniebla`, cambiar `KITCHEN_FOG` y repetir `create_vals_materials.py`.
- Parlante, dial y ampolletas laten en 1-2-3. El borde del pan se pone rojo justo antes de moverse y el de la tecla, azul mientras está hundida.
- Vapor de las tres tapas y de las teteras: **no aparece en `vistas/`**, así que se verá por primera vez en Unreal.
- Frascos: vidrio translúcido delante de la mermelada. Si se ve en mal orden, es su prioridad de dibujo.
- Lluvia y tetera sonando juntas, sin cortes, y en silencio al salir del nivel.
- Luz sin recompilar: `-RCLight=asol=5.2,arelleno=1,aniebla=0.055,aexpo=0.53`. Son estimaciones mías.
- Rendimiento sin medir: unos 200 mil triángulos fijos, 55 materiales en la malla principal, 227 halos y 16 humos. Si pesa, lo primero es juntar materiales.

## Probado, fuera de Unreal
- 22 choques y 10 piezas móviles iguales a los del prototipo; diferencia máxima 0,0001 mm.
- Física C++ contra el prototipo: 196 partidas, 735.231 pasos; 7 divergen, por dos reglas que el C++ tiene a propósito (orden de empuje y recoger al ratón cuando una pieza sube deprisa). Sin esas dos reglas, ninguna.
- Robot: 60 de 60 llegan a la meta, 1 caída en total, entre 41,8 y 61,4 s.
- Vigilante en los 12 niveles y la Plaza con el `RCSim` nuevo: todo bien. Después solo se sumaron las dos funciones de dibujo, que no tocan la física.
- Aguja: 10.932 comprobaciones, sin diferencia. Avisos de pan y teclas: 5.466 instantes, 0 distintos.
- Interfaz con 11 lugares (`menu/ui_test.cpp`): 1.888 comprobaciones, 0 fallas. `menu/lugares.jpg` muestra la tarjeta.
- `vistas/`: arriba el prototipo, abajo lo de esta entrega en WebGL. Diferencia media de 6 a 12 sobre 255. No prueba la luz de Unreal. Ahí faltan el vapor, el quesito y la copa.
- Ensayo del parche y de `unir.py` encima de China: limpio.
- `RCValsActor`, `RCAudioSubsystem` y `RCEnvironment` pasan la sintaxis con cabeceras simuladas. `RCGameMode` y `RCLevelActor` no pasaron por ningún compilador, y los scripts de Python no se ejecutaron en el editor.

## Diferencias con el prototipo
- Los halos se ven algo más suaves y la mesa un poco más clara.
- La letra de las etiquetas es Chango; en las fotos viejas del prototipo salía otra de reemplazo.
- `menu/`: `arte.js` y `etiquetas.cjs` vuelven a dibujar la etiqueta redonda. La postal es una vista del prototipo; cambiarla por una captura de Unreal cuando la haya.
