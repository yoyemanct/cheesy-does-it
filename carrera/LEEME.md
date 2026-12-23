# Carrera en el mismo mapa: núcleo (23-dic). Va después de fisicas-2 y del ratón vivo
`carrera.patch` (patch -p1 -l desde Source/CheesyDoesIt) añade a RCCore: `RCRace` (reglas), `RCBump` (choques, sacados de RCDuel sin cambiar nada: 300 partidas idénticas) y el horario de cestas y globo (`World::bTimetable`: 6 y 11 s de ida y vuelta).
Reglas: cuenta atrás 3 s; puestos de salida al azar; gana el primero; los demás tienen 30 s más; 2,5 s sin choques al salir y al reaparecer; el último, si va a más de 20 m, reaparece un control más adelante y nunca a menos de 5 m del primero. `Order()` da los puestos; `Events` avisa Go, Lead, Finish, LastCall, Over, Lift, Stomp, Hit.
Usar `Race::Step` en vez de llamar a cada `Sim::Step`: el mundo avanza una vez.
Medido fuera de Unreal en París 2 con la máquina que trae el juego (`RCRaceBot`): 210 carreras de 2, 3 y 4, llegan todos; primero 69-70 s, último 75-82 s, 0,4-0,5 caídas cada uno en modo relajado y 1,1-1,4 en normal. 100 más repitiendo mundo, en normal y pidiendo volver al control: llegan todos. Vigilante: 0 fallos. No medido: personas, Unreal, otros lugares.
La parte de Unreal está en `unreal/LEEME.md`.
