# Revisión 1 del código (sobre main b4361f8)
Leído en la nube sin Unreal: nada de esto está compilado ni probado. `git apply revision-1.patch`.

1. **Récord perdido.** Si al cruzar la meta se pulsaba R o se volvía al menú antes de la pantalla final (2,3 s), el tiempo no se guardaba. Ahora se apunta al tocar la meta.
2. **Tirón al sonar algo por primera vez.** Solo París, Plaza, cielos y taller cargaban antes su música y su meta; la cueva, el puerto, Japón, China y la abuela las leían del disco en plena carrera, y todos los lugares hacían lo mismo con sus sonidos propios. Ahora se cargan con el lugar.
3. **Mando desconectado.** El juego seguía y ese ratón quedaba quieto. Ahora se pausa, y al volver puede seguir ese mando u otro.
4. Dos textos que no decían lo que pasa (cielo 2 y Japón). `docs/licencias.md` con licencias, aviso de Unreal y declaración de IA para Steam.

## Comprobar en el PC
- Compila; repetir solo el vigilante de una carrera por lugar nuevo y anotar el peor cuadro antes y después (punto 2).
- `Tests/guiones_interfaz/mando_perdido.txt` con -RCUi: "debe_decir_pausa" tiene que dar modo=pausa y "sigue_con_el_mando_2" modo=juego, con el jugador del mando moviéndose. Si el menú cambió de orden, ajustar las teclas del guion.
- Récord: con otro -RCSaveSlot, `llegada`, cruzar la meta, `tecla R` a los 0,5 s, `estado`; el menú de lugares debe mostrar el tiempo.
- Cuánto tarda en abrir cada lugar: ahora carga sus sonidos ahí. Si alguno pasa de 1 s con la pantalla quieta, pedir un aviso de carga a la interfaz.
