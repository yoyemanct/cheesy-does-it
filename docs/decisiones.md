# Decisiones
## Salto apretado antes de aterrizar
Problema: mantener Espacio en el aire no iniciaba la carga al caer. Opciones: cargar en el aire, ventana de 0,2 s, o cargar al tocar el suelo. Resultado: 320 partidas grabadas, 0 divergencias entre prototipo y C++, y el robot termina 32 de 32. Ganó cargar al tocar el suelo: nunca ignora el botón y no regala saltos altos encadenados.
## Barandas pegajosas
Problema: rozar una baranda a 34 grados bajaba de 6 a 1,1 m/s. Opciones: quitar el roce lateral o girar la rueda a lo largo de la pared. Ganó girar la rueda, porque quitar el roce también cambia las curvas normales. El giro baja a cero en choques frontales. La versión suavizada no se ha medido por ángulo.
## Salto desde plataforma móvil
Problema: al saltar en vertical, la plataforma se iba 1,8 m. Se hereda su velocidad al saltar y se resta al aterrizar.

## Nubes que no se veían
Problema: el nivel de las nubes mostraba una pared gris. Opciones: cambiar la niebla (4 variantes) o la capa de nubes (8 variantes), con la misma cámara. Resultado: la niebla tapaba las nubes y el material del motor trae cobertura -0,2. Ganó quitar la niebla con cobertura 0, densidad 0,03, capa de 1,35 km y dibujo de 30 km; unos 108 fps. Sin niebla quedan a la vista las bases cortadas de los molinos.
## Letras rojas en el queso
Problema: las letras doradas de la banda salían rojas. Causa: la banda no tiene colores de vértice y se une a la corteza, que sí los tiene. Se le dio un material propio en import_assets.py. Queda pendiente el dibujo: la textura original trae el texto "ROLLING CHEESE" montado sobre sí mismo.
## Partidas por guion
Problema: no había forma de probar el juego sin manos. Opciones: simular teclas en Unreal o decidir las entradas en C++ puro. Ganó lo segundo (RCCore/RCScript): el mismo guion corre dentro y fuera del motor. Resultado: 18 partidas iguales paso a paso, también a 30 fps, y las 4 ruedas llegan a la meta sin caídas. Uso: Tests/simular.ps1 fuera; -RCScript=archivo o carpeta dentro. No entra en Shipping.
## Paquete Development y puerto 1985 (22-12-2026)
- Paquete: `RunUAT.bat BuildCookRun ... -clientconfig=Development -build -cook -stage -pak -archive` en `F:\CheesyDoesIt\Paquete`. Ocupa 1079 MB, de los que 393 MB son el `.pdb` (solo para depurar).
- "Sobre las nubes", ruta completa con el queso, RTX 3060, sin VSync: 1600x900, 106 fps (1 % bajo 90); 2048x1152, 95 (85). La primera ejecucion dio 75 (45); la causa de esa diferencia no esta comprobada.
- A 960x540 solo sube a 114 fps: ahi limita el hilo de render (8,8 ms), no la grafica (6,3 ms).
- Puerto 1985: lo abre el registro de trazas de Unreal (`Writer_ControlListen`, TraceLog/Control.cpp) en todas las interfaces, tanto en el editor como en el paquete Development. `bEnableTrace` lo quita, pero exige un entorno de compilacion propio (motor desde el codigo fuente). En Shipping viene apagado por defecto.
## Luz clara y cálida (22-12-2026)
Problema: sombras casi negras, ratón a contraluz en el menú y nubes grises. Opciones: 17 variantes de relleno, exposición, sol y nubes con las mismas dos tomas (Tests/barrer_luz.ps1). Resultado: subir solo el relleno o el cielo casi no se nota, porque la exposición automática lo compensa. Ganó relleno 3 con luz desde abajo, exposición +1,05, sol menos naranja y nubes más densas y dispersas; en la cocina, relleno 4. Una luz suave sigue al ratón solo en el menú. Fps en la salida: nubes 107 antes y 111 después; cocina 100 y 100.
## Efectos a la mitad del volumen
Problema: Unreal bajaba los sonidos mono 6 dB más que la música. Opciones: multiplicar por 2 en el código o importar con dos canales iguales. Ganó lo segundo: sigue el mismo camino que la música y no depende de un número medido.
## Paquete final Shipping y primer arranque (22-12-2026)
- `F:\CheesyDoesIt\PaqueteFinal`: 471 MB, 29 archivos, 0 `.pdb` (Development: 1079 MB). El juego no abrió ningún puerto TCP ni UDP; el 1985 queda cerrado.
- Tiempo hasta el menú (Tests/medir_arranque.ps1): en una carpeta nueva, entre 6,9 y 17,6 s; repetido, entre 2,6 y 3,2 s.
- En el primer arranque el juego gasta 84 s de procesador (12 núcleos ocupados), y 21 s en el repetido. Encaja con preparar efectos gráficos, pero no lo demuestra.
- El precacheo de PSO ya viene activado en 5.9 (`GPSOPrecaching = 1`), así que no había nada que activar. Se probaron tres ajustes (precacheo apagado, sin shaders globales, modo 1), una vez cada uno. No vale para decidir: el control solo ya varía de 7 a 18 s y no se comprobó que el ajuste llegara al juego. Se deja el valor por defecto.
- No usar `-clearPSODriverCache` para medir: borra la caché gráfica de otros juegos del PC.

## París con sus mallas finales (22-12-2026)
- Mallas rojas: Interchange rellena de rojo los colores de vértice que faltan cuando solo algunas piezas los traen. `whiten()` en import_assets.py los pone en blanco.
- Ratón rosado y sombras moradas: 12 variantes medidas contra referencia_arte.jpg. Ganó corregir el color del relleno del cielo (0,48 / 1 / 0,64) y no el del sol, que habría cambiado las luces buenas.
- Halos y humo: esferas instanciadas sin luces. El agua calcula el reflejo del cielo por fórmula.
- Caída al faldón: vuelve sola a los 0,77 s y cuenta una caída. Se detecta por la pieza tocada (`lost`), no por la altura.
- Ruta completa a 1920x1080: 87,7 fps de media y 63,9 en el 1 % peor. Cuadros lentos solo en el primer segundo tras cargar.
- Paquete: `Tests/empaquetar.ps1` y `Tests/probar_paquete.ps1` (lo abre, pulsa el menú y fotografía).
## Partida de 2 a 4 en una pantalla (22-12-2026)
- Controles: se leen antes que la interfaz con un `IInputProcessor` (RCDuelInput). Frente a crear jugadores locales de Unreal, evita la pantalla dividida, el reparto de mandos del motor y que dos personas compartan un teclado a medias.
- Lugares: teclado para el 1 (WASD y Espacio) y el 2 (flechas y Enter); los mandos ocupan los últimos lugares. Cada lugar lo juega el simulado hasta que alguien toca sus controles; el marcador lo avisa con "CPU".
- Escape y P se leen ahí mismo: por Enhanced Input no pausaron en la prueba sin imagen.
- Luz de la plaza: 6 variantes en un arranque (`-RCDuelLights`), medidas en 10 puntos contra referencia_madrid.jpg. Ganó sol 3 y relleno 15. Sin nubes volumétricas: la cámara no ve el cielo.
- El ratón cacao usa las mallas del blanco con otros colores.
- 600 partidas de simulados fuera del motor (`Tests/partidas.ps1`): todas terminan; con cuatro, 53 s de mediana y 142 s la más larga.
- 1920x1080 con cuatro jugadores: 94 fps de media y 68,6 en el 1 % peor.
## Ratón que flotaba y vigilante de física (22-12-2026)
- Lo que se vio: en la medición de pantalla dividida, las vistas 2 a 4 repetían posiciones viejas del primer ratón; la cesta y el globo ya no estaban ahí y cruzaban el aire. Era la herramienta de prueba, no un modo del menú. Ahora cada vista tiene su ratón con física y piloto propios.
- Error real encontrado de paso: con varios `Sim` en un mundo con piezas móviles, cada uno movía la cesta y el globo. Ahora las mueve solo el primero de `World::Sims`. La Plaza Mayor no tiene piezas móviles y no se notaba.
- Error real en La cocina: saltar debajo de una repisa sacaba al ratón de lado 0,6 m. `Sim::Rise` topa con la cabeza. El prototipo tiene el mismo fallo.
- `RCWatch` vigila flotar, atravesar, subir sin motivo, hundirse y dibujo distinto de la física (5 cm). Fuera del motor: `Tests/vigilar.ps1`, todos los niveles en unos 40 s. En el motor sale solo en guiones y partidas.
- Dos ratones no chocan entre sí en la medición de vistas; en la partida de amigos sí.

## 23-12-2026: París 2 y el vals del cielo
- El azar del ruido de nubes, aurora y bruma se calcula en centésimas exactas. Con decimales, dos celdas vecinas redondeaban distinto en la tarjeta y la ola se cortaba en franjas azules.
- Halos del cielo al doble de brillo que en la entrega, para acercarlos al prototipo. Niebla del cielo: 0,077.
- Sombrillas, teclas, botones y fuelles suenan al moverse: llenos a 4 m, nada a 25 m, y solo el más cercano de cada clase.
- París en el paquete, dos pasadas seguidas: 1 % peor de 68,5 y luego 82,5 fps. La bajada es de la primera vuelta, no de la interfaz.
- Tirones de 0,03 a 0,17 s la primera vez que se pasa por un sitio: la traza de un paquete de desarrollo muestra el juego esperando a un shader que Unreal no había preparado («PSOPrecache: Missed»). El de t = 27,52 s del atajo solo sale en Shipping, no siempre, y no se ha podido trazar: se supone de la misma clase. Apagar `r.ShaderPipelineCache` no lo quita. Pendiente al empaquetar: grabar la lista de shaders jugando todos los niveles y meterla en el paquete.
