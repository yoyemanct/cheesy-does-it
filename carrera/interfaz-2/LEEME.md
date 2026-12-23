# Carrera 2: contra la máquina y volver al control (23-dic). SIN COMPILAR en Unreal
Va después de `carrera/unreal/carrera-unreal.patch`: `patch -p1 -l < carrera-2.patch` desde Source/CheesyDoesIt, y copiar `Content/UI/Textos/textos.tsv`.

## Lo principal: una sola persona no debe correr en un cuarto de pantalla
Tal como estaba, `ARCRaceActor` abre una vista por corredor, también para la máquina: quien juega solo vería cuatro cuadros. Ahora solo las personas tienen vista (1 = pantalla completa; 2 + máquina = dos mitades; 3 + máquina = tres cuadros y el mapa). También se dibujan menos vistas.
- `RaceView::Views` (0 = todos) manda en la interfaz; `ARCRaceActor::Begin` recibe `People` y crea a los rivales de la máquina con `SpawnActor<ARCPawn>`, sin jugador local. Con `-RCCarrera=4` (nadie) sigue abriendo una vista por ratón.
- La sala manda a las personas primero en la lista. Si alguien se salió y dejó un hueco, su número en la carrera puede no ser el de la sala.
- Al empezar se cierran los puestos (`CloseSeats`): un mando suelto ya no le quita el lugar a la máquina, que no tiene vista.
- Mandos: `ReadWheel` acepta también RT y LT, que es lo que dice la ayuda y lo que hace el juego de una persona.

## Interfaz
- Sala: puestos libres «Juega la máquina»; con una persona lista ya se puede empezar. Tabla final: «Canela (máquina)», en inglés «Cinnamon (CPU)».
- Tecla de volver (F, Retroceso o X) al pie de cada vista cuando el ratón está tumbado o lleva 8 s quieto (más que el viaje de una cesta). En la cuenta atrás cada vista enseña además las suyas de equilibrio. A la máquina no se le dibujan. Lo decide `FRCRaceFeed` (`RacePlayer::bRetry`); el juego no pone nada.
- Ajustes, Controles: columna nueva «Flechas (con amigos)».

## Comprobado
`ui_test` 1513 comprobaciones y `race_test` 1,4 millones con el RCRace nuevo, 0 fallas; español, inglés, textos 30 % más largos y otras proporciones. `SRCRoot` y `RCRaceFeed`: tipos correctos contra el motor simulado.
**`RCRaceActor`, `RCDuelInput` y `RCGameMode` NO se pudieron revisar ni con el motor simulado**: mirarlos primero si algo falla al compilar. El trozo de `BeginRace` está probado solo sobre esa función, no sobre el archivo entero.
Mirar en Unreal: los ratones de la máquina sin jugador local (que aparezcan y no tapen la cámara), una vista a pantalla completa, y volver al menú.
