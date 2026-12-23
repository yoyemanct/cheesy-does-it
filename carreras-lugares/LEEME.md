# Carreras en todos los lugares, para Unreal (parte 17)

**Nada de esto se ha compilado ni visto en Unreal.** Va encima de `abuela.patch` (parte 16). Los nueve lugares nuevos entran; ninguno queda fuera. París sigue como estaba.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < parches/carreras-lugares.patch` (`RCRaceBot` y `RCSim`).
2. Copiar `archivos/*` a la raíz: `RCRacePlan.h/.cpp` (nuevos), nueve rutas en `Content/Data/Rutas/` y dos programas en `Tests/`. **No borrar `paris.txt`.** Regenerar el proyecto y compilar.
3. No hay que tocar menú ni interfaz: `CanRace` mira si existe la ruta del lugar. Comprobar que `Content/Data/Rutas` entra completa en el paquete.
4. `Tests\vigilar.ps1` en todos los niveles, porque cambia `RCSim`.
5. Por cada lugar: `-RCCarrera=4 -RCCarreraLugar=<id>`, con ids `cueva cielo1 cielo2 cielo3 relojero puerto japon china abuela`.

## Resultados (fuera de Unreal, jugadores simulados)
480 carreras por lugar: 40 en cada combinación de 2, 3 y 4 corredores con cuatro modos (relajado y normal, cada uno solo y con las opciones `m` y `v`).

| Lugar | Carreras | Llegan | Peor combinación | Abiertas | Vigilante | Primero | Último | Caídas por corredor |
|---|---|---|---|---|---|---|---|---|
| cueva | 480 | 1440 de 1440 | 100 % | 0 | 0 | 41 s | 45 s | 0,5 |
| cielo1 | 480 | 1440 de 1440 | 100 % | 0 | 0 | 35 s | 40 s | 0,7 |
| cielo2 | 480 | 1440 de 1440 | 100 % | 0 | 0 | 41 s | 46 s | 1,0 |
| cielo3 | 480 | 1440 de 1440 | 100 % | 0 | 0 | 47 s | 54 s | 1,1 |
| relojero | 480 | 1438 de 1440 (99,9 %) | 98,8 % | 0 | 0 | 42 s | 50 s | 1,5 |
| puerto | 480 | 1440 de 1440 | 100 % | 0 | 0 | 52 s | 61 s | 3,4 |
| japon | 480 | 1440 de 1440 | 100 % | 0 | 0 | 42 s | 48 s | 1,2 |
| china | 480 | 1433 de 1440 (99,5 %) | **97,5 %** | 0 | 0 | 43 s | 50 s | 0,6 |
| abuela | 480 | 1440 de 1440 | 100 % | 0 | 0 | 50 s | 58 s | 1,7 |

- **China:** con 2 corredores y las opciones `mv` y `nmv`, faltaron 2 de 80 en cada una, justo bajo el 98 %. Repetí solo esas dos con 400 carreras nuevas cada una: 1592 de 1600 (99,5 %). Por eso entra. En el caso que seguí paso a paso, el ratón no estaba trabado: se le acabaron los 30 s de la última llamada, porque el último control queda lejos de la meta.
- **Puerto:** es donde más se cae (3,4 por corredor), casi siempre después de un choque.
- **París:** corredor viejo y nuevo dan la misma salida, carácter por carácter, en 12 carreras de 3.
- **Salida:** los puestos de 2, 3 y 4 tienen suelo en los diez lugares; con 4 quedan a 2,2 m o más.
- `bTimetable` no hizo falta: las piezas de estos lugares ya van por reloj.
- Salida completa en `medidas.txt`.

## Cambio en la física: `Sim::Pinched`
En el puerto, un ratón que ya caía por la rendija entre el funicular y el andén quedaba hasta 9 cm dentro del funicular cuando este la cerraba (2 de 100 carreras de 4). Ahora, si cae y una pieza que se desliza lo aprieta contra algo fijo, se pierde ahí mismo, como en el vacío, y vuelve al control. Vale también con un jugador. El vigilante no se tocó. Los 38 guiones de comparación dan archivos idénticos antes y después.

## Cómo piensa el corredor
- La ruta solo tiene un ritmo y puntos de paso, sacados del guion de cada lugar con `Tests/ruta.cpp`. Los saltos no están grabados.
- Cerca de 7 veces por segundo ensaya en copias del ratón y del mundo cercano si puede seguir rodando. Si no, prueba cuándo salir y cuánto cargar, y elige el salto con más margen. Lo confirma justo antes de cargar.
- El ritmo se eligió para que la máquina quede cerca de la medalla de oro y una persona le pueda ganar. Se cambia en la línea `ritmo` de cada archivo.

## Qué mirar en Unreal
- **Rendimiento.** Con 4 máquinas, por cuadro de 60 fps, en mi equipo y con otras pruebas corriendo a la vez: media de 0,3 a 0,7 ms, 99 % bajo 5,5 ms y peor caso 10,7 ms (China). Si hay tirones, bajar `RacePlan::Budget` (250) y volver a medir las llegadas.
- Que el corredor no se vea nervioso al esperar delante de una pieza móvil.
- Nombres, cámara y pantalla dividida en lugares que no son París: solo se han visto en París.

## Límites
- Son jugadores simulados, no personas.
- Los tiempos salen del modelo en C++, no del juego empaquetado.
- `RCRaceActor` y `RCGameMode` no cambian. Solo los leí; no los ejecuté.

## Repetir las medidas
`carreras <nivel.txt> <ruta.txt> <cuántas> <corredores> <semilla> <modo>`, con modo `r` (relajado), `n` (normal), `mv` o `nmv`. Se compila con `Tests/carreras.cpp` y todo `RCCore/*.cpp`.
