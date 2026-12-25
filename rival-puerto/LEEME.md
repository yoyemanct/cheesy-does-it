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

# Segundo parche (25-dic): `rival-fila.patch`, después de `rival-puerto.patch`
Los rivales llegaban a unos 4,5 m/s por detrás del que esperaba en un borde y lo tiraban. Ahora, cerca de un borde, el rival cede el paso hasta 2 s si hay otro más lento justo delante (`RacePlan::Behind`). Tampoco sigue la carrera de un salto si alguien se cruza. Compilado con g++; NO en Unreal.

Carreras de 4 en modo normal, 16 por lugar, con semillas que no se usaron para elegir (antes → ahora):

| Lugar | Caídas por corredor | Choques |
|---|---|---|
| puerto | 3,03 → 2,69 | 13,1 → 8,2 |
| abuela | 1,73 → 0,94 | 11,3 → 7,2 |
| relojero | 1,52 → 1,50 | 4,9 → 3,9 |
| china | 0,70 → 0,58 | 1,1 → 1,2 |
| cielo1 | 0,80 → 0,67 | 2,1 → 1,8 |
| cielo2 | 0,86 → 0,83 | 3,2 → 3,2 |
| cielo3 | 0,95 → 1,14 | 1,9 → 2,4 |
| cueva | 0,34 → 0,50 | 5,5 → 5,6 |
| japon | 1,27 → 1,41 | 6,1 → 8,1 |
| paris | 0,84 → 0,84 | igual |

Media de los diez: 1,20 → 1,11. Llegan todos en los diez lugares, con 2 y con 4, y el vigilante da 0. Con 80 carreras más en los tres que parecían subir: cielo3 1,22 → 1,17, japon 1,25 → 1,25, cueva 0,48 → 0,55 (casi igual).
Descartado: ceder solo rodando, sin cortar el salto (no baja las caídas); mirar más lejos o esperar 4 s (peor).
