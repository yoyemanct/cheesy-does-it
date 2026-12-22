# Decisiones
## Salto apretado antes de aterrizar
Problema: mantener Espacio en el aire no iniciaba la carga al caer. Opciones: cargar en el aire, ventana de 0,2 s, o cargar al tocar el suelo. Resultado: 320 partidas grabadas, 0 divergencias entre prototipo y C++, y el robot termina 32 de 32. Ganó cargar al tocar el suelo: nunca ignora el botón y no regala saltos altos encadenados.
## Barandas pegajosas
Problema: rozar una baranda a 34 grados bajaba de 6 a 1,1 m/s. Opciones: quitar el roce lateral o girar la rueda a lo largo de la pared. Ganó girar la rueda, porque quitar el roce también cambia las curvas normales. El giro baja a cero en choques frontales. La versión suavizada no se ha medido por ángulo.
## Salto desde plataforma móvil
Problema: al saltar en vertical, la plataforma se iba 1,8 m. Se hereda su velocidad al saltar y se resta al aterrizar.
