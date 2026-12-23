# Pantalla de la carrera (23-dic). Va después de idiomas y del núcleo (`RCRace`). SIN COMPILAR en Unreal
Copiar `Source/CheesyDoesIt/RCUI` y `Content/UI` encima (o `carrera-interfaz.patch`, `-p1` desde Source/CheesyDoesIt, sobre el RCUI de idiomas). `SRCRoot` ya trae el arreglo del segundo mando de main 88cef89.
Tests: `ui_test` 1439 comprobaciones y `race_test` (18 carreras de RCRace dibujadas cuadro a cuadro, 1,2 millones de comprobaciones), 0 fallas. `SRCRoot` y `RCRaceFeed`: tipos correctos contra el motor simulado.

## Lo que la interfaz pide al juego (ARCGameMode)
```cpp
bool CanRace(int32 LevelIndex) const;   // verdadero solo en lugares con la carrera medida: hoy París. Sin ninguno, la sala queda como antes
void StartRace(const std::vector<rcui::Seat>& Line, int32 LevelIndex); // en orden de jugador; Seat.Device como en la Plaza
void FillRace(rcui::RaceView& Out) const; // bActive durante la carrera, su pausa y su final
```
`Rematch()` («Revancha» y «Empezar de nuevo») repite lo último, partida o carrera. `HasBots` es solo de la Plaza: la carrera pide dos personas (`Model.bRaceBots` queda en falso hasta que haya un robot que sepa correr).

`FRCRaceFeed` (RCUI/RCRaceFeed.h) hace casi todo `FillRace`: `Begin(n)` al empezar y en cada revancha; `Step(Race, Dt)` una vez por cuadro ANTES de vaciar `Race.Events`; `Fill(Race, World, Out)`. El juego solo agrega:
- `Out.Where` (nombre del lugar) y, por jugador, `Name`, `Device`, `Message` y `MessageOpacity` si quiere avisos suyos.
- Lo que depende de cada cámara, en fracciones de SU vista (0 a 1): `Mouse` (ratón, altura +1.3), `Ring` (anillo del salto), `Pins` (`{jugador, posición}` de cada rival delante de la cámara; altura +2). Ojo: `ProjectWorldLocationToScreen` da píxeles de la pantalla entera salvo que se pida relativo a la vista (`bPlayerViewportRelative = true`).
La interfaz pinta el fundido de cada vista (`Fade`); no usar `FadeTarget` del juego en la carrera.

## Vistas
`rcui::SplitArea(cantidad, índice)` da el rectángulo de cada vista; usar el mismo para las cámaras. Dos: LADO A LADO, no arriba y abajo como trae Unreal. Con la cámara del juego (alto fijo de 54 grados) y el recorrido de París se ve el 92 % de la pista de 2 a 25 m por delante, contra 99 %, pero el ratón y la pista salen al doble de tamaño (225 px contra 113). Tres: tres cuadros y el cuarto para el recorrido; Unreal no trae ese reparto, así que hay que escribirlo (sin probar, confirmar los nombres al compilar):
```cpp
for (int32 I = 0; I < Count; ++I) { const rcui::Area V = rcui::SplitArea(Count, I);
	Viewport->SplitscreenInfo[Tipo].PlayerData[I] = FPerPlayerSplitscreenData(V.W, V.H, V.X, V.Y); }
```
con Tipo = TwoPlayer_Horizontal, ThreePlayer_FavorTop o FourPlayer_Grid, según el que esté activo. En el menú y el final la pantalla sigue dividida: la tabla va encima, al centro.

## Controles
Falta el equilibrio: `FRCDuelInput::Read` solo da dirección y salto. La interfaz dibuja Q y E (WASD), **N y M (flechas)** y LB y RB (mandos): `Input.Bal` debe leer esas.

## Qué se ve
Sala: Arriba y Abajo (cualquiera) o el mouse eligen Plaza Mayor o Carrera y el lugar. Cada vista: número y color, puesto, barra con el avance de todos, reloj; al llegar el primero el reloj pasa a cuenta atrás roja y avisa «¡Canela ya llegó! Quedan 30 segundos» durante 4 s. Al último que reaparece más adelante: «¡Atajo! Reapareces un control más adelante» (2,6 s). Quien llega ve su puesto en grande. Final: puestos, tiempos, «Sin llegar», Revancha, Cambiar ratones, Menú.

## Arreglo de la pantalla de meta
En `interfaz_meta.jpg` el fondo sale vino liso en vez de París: el fundido se queda en 1 en la meta (lo probable: caer al vacío durante el confeti, sin reaparición que lo baje). El Core ya no pinta el fundido en el final.

## Sin comprobar
Unreal, fps con los marcadores, personas jugando, lectura a 1280x720. El inglés lo debe leer alguien nativo.
