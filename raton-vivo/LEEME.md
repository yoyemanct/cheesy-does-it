# Ratón vivo

Capa solo visual que le da vida al ratón. No cambia física, choques, controles ni tiempos. Mismo diseño de ratón.
Video: `antes-y-ahora.mp4` (28 s, prototipo, mismas teclas a los dos lados; la cámara está más cerca que en el juego).

## Qué hace
| Momento | Movimiento |
|---|---|
| Andar | pasos según la velocidad; orejas, cola y bufanda con rebote |
| Quieto 1,4 s | se da vuelta y saluda 2,4 s; después baila en el sitio |
| Pierde el equilibrio | aletea, sale una pata, boca abierta y gotas de sudor |
| Cargar el salto | se aplasta y abraza el queso; tiembla con la carga casi llena |
| Aterriza bien | salto grande y recto: puño arriba; caída fuerte o susto superado: se seca la frente |
| Caída | cuatro, por turno: voltereta, panzazo, corre en el aire, trompo. Cae sobre el queso, ya no dentro |
| Meta | salta, baila el vals y hace una reverencia |
| Amigos (Plaza) | se saludan y se miran; puño al puntuar, triste si no alcanza, aplastado por un pisotón, enojo por un choque, aplauso al ganador |

## Medidas
Resortes (rigidez / freno), pasos internos de 1/120 s:
orejas 250 y 205 / 7 · cola 120 / 9 · bufanda 130 / 8 · aplastarse 520 / 17.
Peligro: empieza al 30 % del límite de inclinación y es total al 62 %.
Pasos: 8 rad por metro, frenados con 1 + v/4,5. Vals: 2,8 pulsos por segundo (168 por minuto), compás 1,0714 s, sacado del reloj de la simulación.
Gestos: entran en 0,08 s, salen en 0,18 s y el peligro los apaga. Lo demás está comentado en `RCLife.cpp`.
Piezas nuevas: `mouth`, `sweatL`, `sweatR`. Son esferas básicas: no hay mallas que importar.

## Integrar en Unreal
Va al final: interfaz > sonido > París 2 y cielo > idiomas > plaza nueva > físicas-2 > **ratón vivo**.
1. `git apply unreal/raton-vivo-sobre-plaza-y-fisicas2.patch` (comprobado sobre plaza-entrega + núcleo de fisicas-2). Otros puntos de partida: `...-sobre-vals.patch` y `...-sobre-aa1a725.patch`; estos dos ya traen el cambio de `Tests/parity.cpp`.
   `unreal/archivos/` son los 8 archivos ya unidos sobre plaza + físicas-2. No copiarlos encima si el PC tiene cambios posteriores.
   El parche no se probó sobre los cambios de idiomas ni sobre la copia real del PC.
2. Copiar `unreal/pruebas/` a `Tests/` y las `vida.js` y `pose.js` de `prototipo/` junto a `traza.cjs`.
3. Compilar y mirar en el editor: tamaño y sitio de la boca y las gotas, material `cacao`, menú con varios ratones y Plaza con 4.

Cambios de API: `Rig.Update(Sim, Wheel, Dt)` ya no recibe el tiempo; `Rig.OnEvent(Evento, Sim)` reemplaza a `BeginFly` y `Reset` sueltos; `Rig.Gesture(...)`, `Rig.Friend`, `Rig.CameraYaw`, `Follow.Facing`.
La carrera u otro modo nuevo tiene que llamar a `OnEvent` con cada evento o el ratón no reaccionará.

Prueba JS contra C++:
`node traza.cjs <p4.js> traza.txt`, compilar `paridad_vida.cpp` con `RCCore/*.cpp` (C++20) y pasarle `traza.txt`.

## Comprobado
- Prototipo, antes contra después con las mismas teclas: 56 partidas de 40 s (7 carpetas de niveles, modo fácil y real, con caídas), idénticas. Casi no avanzan por los niveles: son teclas al azar.
- Las 8 escenas del video en París, incluida una llegada a la meta: idénticas. Plaza con 4 robots, 60 s: idéntica, 4-4-3-4.
- C++ contra prototipo: 24 partidas, 57.600 cuadros, 55 caídas, 24 metas; mayor diferencia 7e-13.
- El núcleo (`RCCore`) compila con g++ sin avisos.

## Sin comprobar
- `RCPawn`, `RCGameMode` y `RCDuelActor` no se han compilado. Nada se ha visto en Unreal ni en el juego empaquetado, y no se han medido fps.
- No lo ha probado ninguna persona.

## Prototipo
`prototipo/jugar-paris2.html` y `jugar-madrid2.html`. Para otro nivel: `node aplicar.cjs <index.html> <salida.html>`. Los originales de `escenarios/` no se tocaron.
`herramientas/` son los guiones de comparación y filmación (rutas de la carpeta de trabajo; ajustar antes de usar).
