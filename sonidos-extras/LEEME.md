# sonidos-extras: el sonido de revancha, caídas, medallas y premios (26-dic)
Va al final, después de `una-mas`. SIN COMPILAR en Unreal y sin oír por nadie.
1. `git apply sonidos-extras.patch`
2. Copiar `archivos/*` a la raíz del proyecto (13 WAV nuevos y `S_Olas` rehecho).
3. `Content/Python/import_audio.py`: debe decir 14 importados, 0 errores.

Momentos y volúmenes: `docs/sonido.md`. Tabla original: `juego-queso/sonido/extras/LEEME.md`. Cambios frente a ella:
- En la cueva cada control ya suena con `S_Leccion`; ahí no suena `S_Vas_*`, solo sale el letrero.
- `S_Queso_Escapa` va sin atenuación, como el resto de los efectos del juego: la cámara siempre está cerca y ya suena a .20.
- `S_Revancha` solo en el botón «Revancha» del final entre amigos; «Empezar de nuevo» en la pausa sigue con `S_Boton`.
- `S_Desafio` y `S_Premio` esperan a que termine la repetición si sale sola, y no se repiten al volver a verla.

## Probado sin el motor
`pruebas/ui_test.cpp`: 7.219 comprobaciones, 0 fallas (letras de `una-mas/pruebas/letras`), con Revancha sonando una vez y sin el clic normal. El resto del código solo pasó por la revisión de sintaxis con un sustituto de Unreal.

## Qué mirar en Unreal
Con `-RCAudioOut=archivo.wav` quedan anotados los sonidos y su hora.
1. `caidas.txt`: tras S_Caida, S_Queso_Escapa_n a los 0,25 s; S_Todas_Caen sin S_Caida ni S_Porrazo encima; al saltarla, `corte_repeticion`.
2. `volver.txt`: S_Desafio y, 1,3 s después, S_Premio.
3. Una carrera con repetición: S_Repeticion y S_Camara_Lenta; en pausa, la segunda se detiene.
4. Pico total menor que 1.
