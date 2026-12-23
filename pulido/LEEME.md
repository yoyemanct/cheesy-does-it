# Pulido, después del tercer paquete (o antes, si se está compilando algo del mismo archivo)
1. `rival-camara.patch` (-p1 -l desde Source/CheesyDoesIt; SIN COMPILAR): en la carrera, un rival entre la cámara y el ratón propio deja de dibujarse solo en esa vista. Mirar la salida con 1 persona y 3 máquinas, y que no parpadee. Si `HiddenActors` no afecta a las sombras, está bien así.
2. Manchas negras de sombra en paredes con pantalla dividida: comparar misma cámara con 1 y 2 vistas; probar por separado `r.Lumen.*` (caché por vista), `r.Shadow.Virtual.*` y DFAO. Quedarse con el cambio más barato y anotar fps.
3. Consejo de teclas visible tras cruzar la meta: apagarlo cuando `bDone`.
4. Pausa de 0,2 s al salir la pantalla final de la Plaza (¿texturas o fuentes de la tabla cargadas en ese momento? precargarlas al entrar).
5. Costura de la aurora en el cielo 2.
6. Tirón de 0,1 s en el atajo de París: ya descartados sonido, texturas y shaders. Mirar recolección de basura (`gc.TimeBetweenPurgingPendingKillObjects`, `gc.IncrementalBeginDestroyEnabled`) y las páginas de sombra virtual al abrirse la vista.
