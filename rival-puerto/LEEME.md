# Rival en el puerto (24-dic). Va después de pulido-1
Aplicar `rival-puerto.patch` con `git apply`. También entra limpio sobre main b4361f8. Compilado con g++ y probado fuera de Unreal; NO compilado en Unreal.

- `RCRacePlan.cpp`: `PlanLinger` de 0,7 a 0,4 s. El rival exigía 0,7 s de toldo por delante para saltar; al no hallarlo se quedaba quieto hasta que el toldo se recogía.
- `RCVals.cpp`: usa su propia `ValsPi`. Antes tomaba `Pi` de otro archivo y solo compilaba si Unreal unía los dos. Mismo valor, mismo dibujo.

Medido con rivales simulados, caídas por corredor en el puerto:

| Prueba | Antes | Ahora |
|---|---|---|
| Solo, relajado (40) | 2,10 | 0,60 |
| Solo, normal (40) | 2,33 | 0,78 |
| Carrera de 4, normal (12) | 4,19 | 3,23 |

En los otros nueve lugares (12 carreras de 4 cada uno) llega el 100 %, el vigilante da 0 y las caídas cambian 0,08 o menos, salvo cielo3, que baja de 1,27 a 1,02.
Descartado: dejar los toldos abiertos más tiempo (casi no ayuda) y bajar también `PlanAdvance` a 0,25 (en el taller dos no llegan).
En Unreal: repetir `Tests/carreras.ps1` y el vigilante.
