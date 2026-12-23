# Calidad de imagen para PC modestos (23-dic). SIN COMPILAR. Parte 10, después del taller
Opciones ya tiene pantalla, resolución, calidad (4 niveles) y sincronía. Falta saber si los niveles bajos se ven bien y cuánto rinden, y elegir uno al abrir por primera vez.
`graficos.patch` (`-p1 -l` desde Source/CheesyDoesIt): `TuneGraphics` mide el PC la primera vez y parte en ese nivel; después no toca nada. `-RCMedirPC` lo fuerza en una prueba. Quien ya tenía partida guardada lo hará una vez.

Medir (Shipping, un solo Unreal, sin sincronía vertical), en los 4 niveles, a 1920x1080 y además 1280x720 en Baja: París, el cielo más pesado, Plaza con 4 y carrera con 4 vistas. Anotar fps medio, 1 % peor, milisegundos de tarjeta gráfica (`stat gpu` o ProfileGPU en desarrollo), memoria de video y el nombre de la tarjeta y del procesador de este PC.
Con eso, estimar por comparación una tarjeta como la GTX 1650 y otra integrada: es una estimación, decirlo así.

Mirar (una captura por nivel de calidad y lugar, misma cámara):
- Baja y Media apagan Lumen (`sg.GlobalIlluminationQuality` 0 y 1): si las sombras quedan negras o el camino se distingue peor, compensar con luz de relleno solo en esos niveles (SkyLight o RCLight), sin cambiar Alta ni Épica.
- El borde de las plataformas y la sombra bajo el ratón deben verse en Baja: sin esa sombra no se calcula el salto. Si desaparece, dejar una sombra simple bajo el ratón en todos los niveles.
- Baja usa escala de resolución 50 %: si la rueda o la pista se ven borrosas, subirla (`sg.ResolutionQuality`) hasta 67 y volver a medir.
Meta: 60 fps de media y 1 % peor sobre 50 en Baja para la GTX 1650 estimada.
