# una-mas: tres motivos para otra partida (26-dic)
Va al final, después de `ajustes-union`: `git apply una-mas.patch` y `python unir.py <proyecto>` (8 textos, cinco idiomas). SIN COMPILAR en Unreal. Reglas del prototipo: `juego-queso/enganche/jugar/LEEME.md`.

- **Todas tus caídas a la vez** (`RCCore/RCTumble`): jugando solo, al llegar se repite el tramo donde más se cayó, con hasta 12 ratones que caen en el mismo instante; 3,7 s. Sale sola una vez por lugar (`FilmsSeen`) y luego con el botón «Ver mis N caídas». Se salta con salto o Enter.
- **El queso se escapa** (`rc::Runaway`, en `PlayerRig`): solo dibujo, 5 s. Apagado entre amigos, porque allí el queso tumbado aún estorba.
- **«¡Vas para plata!»** (`rc::PaceFor`): en los controles, solo sin récord propio y nunca en negativo. Las partes por control están medidas en los 10 lugares; si cambia un recorrido, volver a medirlas.

## Diferencias con el prototipo
- Las piezas móviles estaban en otro sitio en cada intento. Se eligen las caídas que calzan con las piezas de una misma hora, para que nadie ruede por el aire. Por eso puede haber menos ratones que caídas.
- Quien cae al vacío se alinea cuando ya va medio metro abajo, no al desaparecer: así se ve la caída.
- La cámara prueba nueve lados y evita paredes. El botón va junto al título; el próximo premio sigue abajo.

## Probado sin el motor
`Tests/extras`: 10 lugares, 40 vueltas en cada uno con un robot torpe. Ningún ratón flota, el mundo, el tiempo y las caídas quedan igual al cerrar, y elegir tarda menos de 10 ms. `pruebas/ui_test.cpp`: 7.217 comprobaciones, 0 fallas.
Con caídas muy repartidas, cerca de un tercio queda fuera de la franja vertical del centro; las del grupo principal entran casi todas. Un 4 % queda tapado por algo.

## Qué mirar en Unreal
1. `Tests/guiones_interfaz/caidas.txt` con `-RCUi`, `-RCSaveSlot=pruebacaidas`.
2. Fps con 12 ratones (son unas 360 piezas) y si hay un tirón al crearlos: se crea uno por cuadro durante el confeti.
3. Que el queso suelto no se vea doble al levantarse y que el ratón caiga al suelo, no sobre un queso que ya no está.
4. Que la música no salte al empezar y al terminar la repetición.
5. Dos vueltas del mismo guion, con y sin esto, dan el mismo tiempo.
