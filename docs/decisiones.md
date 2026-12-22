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