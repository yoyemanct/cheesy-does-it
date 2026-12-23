# Carrera en Unreal (23-dic). SIN COMPILAR
Orden dentro de la parte 8, desde Source/CheesyDoesIt: 1) `carrera/carrera.patch` (núcleo) · 2) `carrera/interfaz/` (RCUI + Content/UI) · 3) `carrera/unreal/carrera-unreal.patch` (`patch -p1 -l`) y copiar `carrera/unreal/Content/Data/Rutas` a `Content/Data/Rutas`. No copiar `carrera/RCCore`: ya es el resultado final de 1+3.
4) `carrera/interfaz-2/carrera-2.patch` (`patch -p1 -l`) y su textos.tsv: una sola persona corre a pantalla completa contra la máquina; solo las personas tienen vista. Mirar también ese caso (1 persona y 3 máquinas) y volver al menú. Compilar una sola vez, con los cuatro pasos puestos.
Comprobar que `Content/Data/Rutas` entra en el paquete: sin ese archivo no aparece la carrera (`CanRace`).

Qué añade
- `ARCRaceActor`: vistas (un jugador local por corredor, reparto de `SplitArea`), cámaras, anillos de color (apagados mientras no se choca), sonidos, chispas, gestos, `FillRace`.
- `RaceBot`: la máquina corre en los puestos libres, con la ruta medida. `Race::Retry` y regreso desde tejados sin salida.
- `FRCDuelInput::ReadWheel` y `TakeRetry`: equilibrio Q/E, N/M, LB/RB; volver al control con F (WASD), Retroceso (flechas) o X (mando).
- `ARCGameMode`: CanRace, HasRaceBots, StartRace, FillRace, RaceTick.
- Prueba sola: `-RCCarrera=4 -RCCarreras=2 -RCCarreraFotos=2/20/45 -RCCaptureDir=...` (sala libre: corre la máquina en todas las vistas). Deja `carreras.txt` con llegadas, caídas, fps y vigilante, y fotos.

Medir y mirar
1. 2, 3 y 4 vistas en Shipping 1920x1080, una sola vez Unreal abierto: fps medio, 1 % peor. Vigilante 0 malos. Todos llegan.
2. Fotos: cada cámara en su cuadro y la interfaz calzando con ella; con 3 vistas, el cuarto cuadro queda para el mapa (que no se vea basura ni imagen vieja debajo); marcas de rivales sobre su ratón; misma luz que con una vista (antes con 3 y 4 parecía bajar la iluminación: comparar).
3. Dos personas simuladas en un teclado (WASD y flechas) con equilibrio y volver al control; pausa; revancha; menú y luego un jugador normal: una sola vista, ratón elegido, rueda elegida, cestas y globo como siempre.
4. Luego Plaza Mayor: sin cambios.

Medido fuera de Unreal (París 2, `carreras.cpp`): 210 carreras de 2 a 4, llegan todos; primero 69-70 s, último 75-82 s. Además 100 carreras en el mismo mundo (revancha), con equilibrio normal y pidiendo volver al control: llegan todos, vigilante 0. No medido: personas, mandos reales.
