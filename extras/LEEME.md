# extras: razones para volver a jugar

Va después de `rival-puerto` (sus dos parches) y antes de la entrega de la interfaz «volver a jugar». Un solo commit: `git apply --index extras.patch`.
**No se ha compilado en Unreal.** Las reglas (RCCore) sí se compilaron y probaron fuera del motor; el código de RCGame solo pasó por un compilador con remedos de las clases de Unreal, que no garantiza que enlace.

## Qué trae
- **Revancha**: cuando llegan todas las personas, quedan 4 s en vez de hasta 30 para la máquina (`RaceRules::People`, `Rush`). `rc::Series` cuenta victorias y rachas entre revanchas, en la carrera y en la Plaza.
- **Repetición de la peor caída** (`RCTape`, `RCReel`): una vez antes de la tabla, a pantalla completa, 3 a 4 s, más lenta en lo mejor. Se salta con el botón de saltar, Escape o Start. Se puede volver a ver desde el final. Prefiere caídas de personas, con empujón, del que iba primero y cerca de la meta.
- **Fantasma del récord** (`rc::Ghost`): solo con un jugador. Un archivo por lugar y modo, `<partida>_fantasma_<lugar>.sav`, de 13 a 32 KB. Se rechaza si está roto o si el recorrido cambió. Da la diferencia al pasar por cada control.
- **Desafío del día** (`RCAwards`): sin internet, según la fecha del PC, igual para todos. Pasa por todos los lugares antes de repetir. Retos: tiempo de plata, sin caídas, todos los quesitos. Racha de días.
- **Premios** (`rc::AllAwards`): 6 quesos y 8 bufandas. Solo cambian el color; se ganan con medallas o con la racha, y se calculan de los tiempos guardados.

## Cambia lo que había
- Las ruedas chapa, ficha y dona ya no se usan (`WheelIndex` = 0): se parecen al video de referencia. Siguen con `-RCTodos` en versiones de prueba. Hasta que entre la interfaz nueva, el garaje todavía las muestra.
- La tabla de medallas se copió a `rc::AllMedals`; la de `SRCRoot.cpp` la quita la interfaz.

## Pasos en el PC
1. Aplicar y compilar. Si falla, mirar primero `RCExtras.cpp`, `SetForceDisableSplitscreen` en `RCRaceActor.cpp` y `GetComponents` en `RCPawn.cpp`.
2. Crear los materiales: `Content/Python/make_award_materials.py` (`M_RCCheese` y `M_RCGhost`). Sin `M_RCGhost` el fantasma no se dibuja, a propósito; sin `M_RCCheese` el queso conserva su color. Los dos dejan aviso en el registro.
3. Repetición: `-RCCarrera=4 -RCCarreras=2` en puerto. Debe terminar cada carrera, mostrar la caída a pantalla completa y volver a las 4 vistas. Repetir con 1 vista.
4. Fantasma: terminar un lugar dos veces con `-RCSaveSlot=prueba` (nunca con la partida real). Mirar que sea translúcido, sin sombra, que no tape al jugador y que la rueda no salga gris (la malla es Nanite y el material translúcido usa la de reserva).
5. Bufandas en los cuatro ratones y los 6 quesos: que cambie el color y no quede una pieza sin teñir.
6. Volver a pasar el vigilante en puerto y París, y medir fps con el fantasma.

## Límites conocidos
- El fantasma sigue el cronómetro de la vuelta, no el reloj de las piezas móviles: puede verse sobre una plataforma que ahora está en otro sitio.
- Los tiempos de medalla son provisionales, de jugadores simulados. Si cambian, cambian los premios ya ganados: fijarlos antes de lanzar.
- Al bajar un escalón de golpe, el fantasma puede apartarse hasta 0,3 m durante un cuadro o dos.

## Prueba sin Unreal
`g++ -std=c++20 -O2 -ISource/CheesyDoesIt -ITests Tests/extras.cpp Source/CheesyDoesIt/RCCore/*.cpp -o extras && ./extras <carpeta de niveles .txt> . 12`
79.516 comprobaciones, 0 malas (también con los detectores de errores de memoria, con menos carreras).
