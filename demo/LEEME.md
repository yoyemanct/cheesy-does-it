# Demo de Steam: la cueva y París (parte 18)

**Nada de esto se ha compilado ni visto en Unreal.** Rehecha sobre el código real: main `b4361f8` con `revision-1.patch` encima. Orden: revisión, demo, `interfaz/pulido-1`. Es una opción de compilación, no otra rama: sin ella, el juego completo queda igual, salvo el consejo de teclas (abajo) y que adopta la partida de la demo.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < demo.patch`. Ensayado desde cero: entra limpio, sin desplazamientos.
2. Copiar `archivos/*` a la raíz (postales, etiquetas y un guion de prueba).
3. `python unir.py <proyecto>`: suma 6 textos (es, en) a `textos.tsv` y corrige uno en inglés.
4. Regenerar el proyecto (hay dos archivos nuevos: `RCGame/RCDemo.h` y `.cpp`) y compilar.
5. Ver la demo sin empaquetar, en una versión de pruebas: `-RCDemo -RCSteam=480 -RCSaveSlot=pruebademo -RCUi=Tests\guiones_interfaz\demo.txt`. Sin `-RCSteam` no debe salir el botón. 480 es el número de ejemplo de Valve.
6. Paquete: `Tests\empaquetar.ps1 -Demo`, en `F:\CheesyDoesIt\PaqueteDemo` o en la carpeta de `-Destino`. Con `-Pruebas -Demo`, en `Saved\PaquetePruebasDemo`.

## El número de Steam
Un solo sitio: `SteamApp` en `RCGame/RCDemo.h`. Va el del **juego completo**, no el de la demo. Con 0, como ahora, no hay botón. Con número, abre `steam://store/<número>` (en Steam la persona ya tiene su cuenta abierta) y, si falla, la página en el navegador.

## Qué cambia en la demo
- **Lugares:** se juegan la cueva y París. El resto sale con candado y «En el juego completo». Con número de Steam, elegir uno cerrado abre la página; sin número, no hace nada.
- **Con amigos:** solo la carrera en París, con personas o máquina. La Plaza Mayor sale cerrada.
- **Final de París:** primero el resultado con su medalla; «Seguir» o Esc lleva siempre a la despedida, y «Repetir» no. En la carrera sale una vez por sesión, al ir al menú, para no cansar en cada revancha.
- **Menú:** cartel «DEMO» junto al logo. Valve pide que se distinga en la tienda; dentro del juego es decisión mía.
- El cierre está también en `RCGameMode` (`ChooseLevel`, `NextLevel`, `StartRace`, `StartDuel`), no solo en los botones.

## Guardado
La demo escribe en `CheesyDoesItDemo` y el juego completo en `CheesyDoesIt`, misma carpeta. Si el completo no tiene partida, sigue la de la demo: tiempos, quesitos y ajustes. Si ya tiene la suya, no las mezcla. **Por qué dos archivos:** una demo vieja que abriera la partida del juego completo borraría los datos nuevos que no conoce. Para pasar la partida a otro PC, al crear la demo en Steamworks habrá que llenar «Shared cloud APP ID».

## Consejo de teclas tras la meta (arreglado, vale para todo el juego)
El consejo se apagaba al guardarse el primer tiempo, y eso pasa unos segundos después de cruzar. Ahora se apaga al cruzar, junto con el de equilibrio. Es el punto 3 de `pulido`: ya no hace falta hacerlo ahí.

## Probado, fuera de Unreal
- `pruebas/ui_test.cpp`: 2.064 comprobaciones, 0 fallas; con teclas y mouse, con y sin número de Steam.
- `pruebas/guardado/probar.py`: compila y ejecuta el código real que carga, guarda y elige lugar, sacado de `RCGameMode.cpp` y `RCDemo.cpp`, con un motor mínimo. 0 fallas en la demo compilada y con `-RCDemo`. También comprueba que en la demo solo se corre en París y en el juego completo en los diez lugares.
- `pruebas/probar_ps1.ps1`: PowerShell lee los dos guiones sin errores y las seis combinaciones de `empaquetar.ps1` dan la carpeta y las opciones correctas. No empaqueta nada.
- `fotos/`: español e inglés.

## Qué pasó por un compilador
| Archivo | Estado |
|---|---|
| `RCUICore.cpp/.h`, `RCUITexts.inl` | Compilados y ejecutados |
| `SRCRoot.cpp/.h` | Solo tipos, contra un motor simulado |
| `RCDemo.cpp/.h` | Compilados y ejecutados con un motor mínimo, no con las cabeceras de Unreal |
| `RCGameMode.cpp` | Solo los trozos de guardado, elección de lugar y `CanRace`. **Sin compilar:** `StartDuel` |
| `empaquetar.ps1`, `probar_paquete.ps1` | Leídos por PowerShell 7; sin empaquetar |
| `RCGameMode.h`, `CheesyDoesIt.Build.cs` | **Ninguno** |

## Qué mirar en Unreal
- Que `-ubtargs` acepte dos `-ProjectDefine` seguidos (solo con `-Pruebas -Demo`).
- Que el paquete normal, hecho después del de la demo, salga completo: comparten carpeta de compilación.
- Guardar en el paquete demo, abrir el completo sin partida y comprobar que ve el tiempo. **Antes, respaldar la partida existente.**
- **Tamaño y contenido:** el paquete demo lleva dentro las mallas, la música, las fotos y las rutas de todos los lugares, aunque no se puedan abrir. `DirectoriesToAlwaysCook` pide las carpetas enteras y todo está mezclado en ellas; quitarlo hay que hacerlo y probarlo con Unreal.
- El botón de Steam desde pantalla completa.

## Postales y etiquetas
Eran un dibujo provisional que en la demo quedaba a la vista de todos. Ahora son vistas del prototipo; cambiarlas por capturas de Unreal cuando las haya.

Las etiquetas redondas de China y Japón seguían con la dificultad vieja (Curado y Semicurado); ahora dicen lo mismo que su ficha (Semicurado y Tierno). En inglés, la dificultad 3 decía «Medium, medium»: pasa a «Semi-aged, medium», en la tabla y en sus etiquetas.
