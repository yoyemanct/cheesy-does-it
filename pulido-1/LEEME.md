# Pulido 1 de la interfaz

**Sin compilar ni ver en Unreal.** Sale de mirar las capturas reales de `capturas-unreal/`. Va después de main `b4361f8`, `revision-1` y `interfaz/demo`.

## Pasos
1. Desde la raíz del proyecto: `patch -p1 -l < pulido-1.patch`.
2. `python unir.py <proyecto>`: corrige 24 textos, suma 8 y quita uno que ya no se usa. Se puede repetir.
3. Compilar. No hay archivos nuevos de código.

## Qué se corrigió
Comparación en `fotos/antes-despues.jpg` (izquierda, antes).
- **Partida:** el tiempo y los quesitos se perdían sobre fondos claros (puerto, cocina). Ahora van sobre una placa oscura.
- **Meta:** decía «te faltaron 0,77 s» cuando los tiempos a la vista daban 0,76. Ahora todo se calcula con las centésimas que se ven.
- **Lugares:** récord, oro y quesitos en tres columnas del mismo tamaño; sin récord sale «-». Los puntos ya no sobresalen de la primera y la última etiqueta.
- **Carrera:** los rivales pegados se separan en la barra. En el mapa de tres jugadores, las fichas se apilan. El lugar se nombra igual que en «Lugares».
- **Tabla final:** «Menú principal» ya no sale con letra más chica.
- **Plaza Mayor:** nombres del mismo tamaño y quesitos por ganar más visibles.
- **Barra de avance:** el mástil de la bandera se perdía en la franja oscura.
- **Inglés:** `Garage` pasa a `Customize`, `Real` a `Realistic`, y otras frases traducidas al pie de la letra. Sigue faltando que lo lea una persona nativa.
- **Español:** «punto de control» en todas partes; «Entrar / Listo» en la sala.

## Nuevo
Fotos en `fotos/nuevo.jpg`.
- **Créditos:** última fila de Ajustes > Juego, solo desde el menú principal. Aviso de Unreal, letras y bancos CC0, según `docs/licencias.md`. Sin nombres de personas del proyecto.
- **Mando desconectado:** la pausa que agregó `revision-1` ahora dice «Se desconectó un mando. Vuelve a conectarlo o usa otro.»
- **Licencias:** `empaquetar.ps1` copia `Content\UI\Licencias` a `Windows\Licencias`, a la vista. La licencia de las letras viaja con el juego y dentro del pak nadie la vería.

## Probado, fuera de Unreal
- `pruebas/ui_test.cpp` (reemplaza a la de la demo): 2.479 comprobaciones, 0 fallas; español, inglés y textos alargados.
- Las pruebas de guardado y de los `.ps1` de la demo, repetidas con esto encima: 0 fallas.
- Ensayo desde cero de los tres parches en orden: entran limpios y dan el mismo código que probé.

## Qué pasó por un compilador
| Archivo | Estado |
|---|---|
| `RCUICore.cpp/.h`, `RCUITexts.inl` | Compilados y ejecutados |
| `SRCRoot.cpp` | Solo tipos, contra un motor simulado |
| `RCGameMode.h/.cpp` (`LostPad`, `bLostPad`) | **Ninguno** |
| `empaquetar.ps1` | Leído por PowerShell 7; la copia de licencias no se ejecutó |

## Qué mirar en Unreal
- Desconectar un mando en plena partida: sale la frase; al seguir y pausar a mano, ya no.
- Que el paquete tenga `Windows\Licencias` con los textos de Chango y Rubik.

## Pendiente
El cartel «META» está en las mallas de los niveles: cambiarlo por una bandera sin letras cuando se vuelvan a exportar.
