# Sonido
Niveles de referencia (multiplicadores de volumen, archivo ya normalizado). La rueda debe quedar SIEMPRE bien por debajo de la música y los efectos: el autor rechazó el ruido de fondo del primer video.
Rueda .10 a velocidad máxima (proporcional a la velocidad, 0 parada o en el aire) · Música .38 · Carga .30 (se corta con 30 ms al soltar) · CargaLista .35 al llegar a carga completa · Salto .55*(.6+.4*carga) · Aterrizaje min(.75, .09*impacto), solo si impacto>2 · Golpe min(.7, .12*impacto), solo si >1.2 · Caida .60 · Porrazo .70 · Vacio .45 · Quesito .40 · Control .50 · Meta .70 · Raton .45 · Boton .40
Aterrizaje, Golpe, Caida y Raton tienen variantes _1 a _3: elegir al azar, tono ±4 %.
Auditoría (medir en cada versión): rueda al menos 12 dB bajo la música; pico total menor que 1; nada continuo por encima de 4 kHz; volumen de música y de efectos por separado. La última palabra es del oído del autor.

# Origen y licencia (para Steam)
Todos los S_*.wav: creados desde cero por código (crear_sonidos.py, escrito con Claude); sin muestras de terceros, sin costo. Declarar en Steam como contenido hecho con ayuda de IA.
Alternativa si alguno no convence: paquetes de audio de Kenney (https://kenney.nl/assets/impact-sounds), CC0; confirmar la licencia en la página de cada paquete antes de usarlo.

# Auditoría del 22-12-2026 (Unreal, Tests/grabar_audio.ps1)
Música -26,0 dB; rueda sola a velocidad máxima -40,4 dB: 14,4 dB por debajo. Pico de una partida entera con todo: 0,46. Bucle de música sin corte en la unión. S_Carga se corta al soltar. La música no se reinicia con pausa ni reintento, y baja a la mitad en pausa. Los tres volúmenes se guardan entre arranques.
Los efectos mono se importan en estéreo (import_audio.py): Unreal los bajaba 6 dB más que la música.