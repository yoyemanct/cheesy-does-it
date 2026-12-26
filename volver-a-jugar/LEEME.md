# Volver a jugar: revancha, peor caída, fantasma, desafío del día y premios

**Sin compilar ni ver en Unreal.** Va después de `extras` y de `idiomas-3`, en ese orden.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < volver-a-jugar.patch` (solo toca `RCUI`; sin archivos nuevos).
2. `python unir.py <proyecto>`: 45 textos nuevos en los cinco idiomas. Se puede repetir.

## Qué se ve
- **Revancha:** en la tabla final, columna «Victorias», con las rondas que lleva ganadas cada uno en esa sala.
- **Peor caída:** franjas arriba y abajo, quién se cae y quién lo empujó, sin marcadores. Se vuelve a ver con un botón chico en el final de la carrera.
- **Fantasma:** su marca en la barra de avance y la diferencia unos segundos tras cada control (verde si voy ganando). Se apaga en Ajustes > Juego; esa fila solo sale si hay algún fantasma guardado.
- **Desafío del día:** segunda opción del menú, con su tarjeta (lugar, reto, racha, tiempo que queda) y su propio final. Si alguien lo cumple jugando el lugar por su cuenta, lo dice una cinta en el final normal.
- **Premios:** «Rueda y ratón» pasa a ser «Ratón y queso»: 6 quesos y 8 bufandas como muestras de color. Los cerrados llevan candado y dicen cuánto falta. Lo recién ganado sale en una cinta sobre el final.

## Decisiones
- Muestras de color y no barras: los premios no cambian cómo rueda, así que las barras de velocidad, salto y equilibrio sobraban.
- Los umbrales, colores y tiempos de medalla salen de `RCAwards`; aquí no hay copia. Se borró `RCMedals` de `SRCRoot.cpp`.
- «Desafío» en el final solo si se entró por el desafío (`bFromDaily`), porque `InDaily()` también es verdadero al jugar ese lugar desde «Lugares».

Premio nuevo: además de `RCAwards.cpp`, una fila `Award_<id>` con los cinco idiomas.

## Segunda pasada (26-dic, tarde)
- Al llegar se ve el premio más cercano («Próximo premio: Brasa, 6 de 8»); en el desafío, el de días seguidos.
- Quien nunca terminó un lugar no ve el desafío del día: primero va a la cueva.
- Los premios de días seguidos muestran la racha de ahora. Con la mejor racha seguirían diciendo «2 de 3» después de perderla.
- La columna de victorias lleva título: la medalla sola se confundía con las de tiempo.
- «Termina en 1 h» y «Racha: 1 día» en vez de «Quedan 1 h» y «1 día cumplido».
- Traducción: 5 textos en chino más los puestos (第1名), 1 en japonés y 2 en portugués, tras releerlos sin mirar el español. Los releí yo; sigue faltando una persona nativa.

## Probado, fuera de Unreal
- `pruebas/ui_test.cpp` (carpeta `pruebas/letras`): 6.879 comprobaciones, 0 fallas, en los cinco idiomas y dos formas de pantalla.
- `SRCRoot` revisado con remedos de las clases de Unreal, junto al código de `extras`; no garantiza que compile.
- Orden completo ensayado desde cero: `rival-puerto`, `extras`, `idiomas-3` y esto entran sin conflictos.
- Muestra en `fotos/resumen.jpg` (dibujos de la prueba, no capturas del juego).

## Qué mirar en Unreal
- Al elegir queso o bufanda, que el ratón del fondo cambie de color y el foco se quede donde estaba.
- Que la repetición no deje ver marcadores y que al terminar vuelva la tabla con «Revancha» elegida.
- Que la marca del fantasma en la barra coincida con el fantasma en la pista.
