# Música y sonidos por lugar
Todo es WAV de 48 kHz y 16 bits, en `wav/`. Para oírlo rápido: `escuchar/novedades-version-2.mp3` (lo nuevo) o los MP3 completos de esa carpeta; `vals-por-lugar.mp3` y `efectos-por-lugar.mp3` son de la versión 1. En `lugares.zip` va solo lo que se importa.

## Versión 2 (auditoría del 23-dic). Mismos nombres, misma duración: reemplaza a la anterior
La versión que el dueño aprobó está completa en `aprobada-2026-12-23/` (lugares.zip, código y MP3).
- Antes la segunda vuelta sonaba casi igual que la primera. Ahora empieza con un respiro: un solo de otro instrumento con poco acompañamiento. Después crece con una línea nueva y termina más llena. En los silencios de la melodía responde otro instrumento.
- S_Papel, S_Carpa y S_Sombrilla usan hojas y telas reales. Los demás sonidos no cambiaron.
- Nuevo: El puerto de los cerros (S_Musica_puerto, S_Meta_puerto y 11 sonidos). Los ciclos salen de escenarios/puerto/nivel_puerto.js; si cambian, mandan esos datos.
- Papel, carpa y fuelle quedaban casi tapados por la música: suben de volumen en la tabla. Pandereta baja.

- Añadido después: La catedral de queso, recorrido nuevo (S_Musica_cueva, S_Meta_cueva y 9 sonidos). Los ciclos salen de escenarios/cueva2/nivel_cueva2.js. Nada de lo anterior cambió.
- Añadido después: La cocina de la abuela (S_Musica_abuela, S_Meta_abuela y 12 sonidos). Los ciclos salen de escenarios/cocina2/nivel_cocina.js.

## Música: la misma melodía en cada lugar
168 pulsos por minuto, 3/4, compás de 1,0714 s. Cada pieza dura 96 compases (102,857 s) y se repite sin corte: el tema suena dos veces, la segunda con otro solista y otra intensidad. 96 es múltiplo de los ciclos de las piezas que siguen el vals (2, 4, 6 y 8 compases).

| Archivo | Nivel | Suena con |
|---|---|---|
| S_Musica_cueva | La catedral de queso (primer nivel y demo) | clarinete, arpa, kalimba, campanillas con eco de gotas, chelo; el UN-dos-tres muy claro |
| S_Musica_abuela | La cocina de la abuela | orquesta de salón (violines, clarinete, trompeta con sordina, piano vertical) que sale de una radio antigua: cada vuelta empieza chica, como en el parlante, y luego llena la cocina |
| S_Musica_paris | París | acordeón, guitarra, contrabajo, violín, destellos de carrusel |
| S_Musica_cielo1 | Vals del cielo, noche | campanillas, arpa, flauta, cuerda, acordeón lejano |
| S_Musica_cielo2 | aurora | vibráfono, arpa, acordeón, tic de metrónomo en cada pulso |
| S_Musica_cielo3 | amanecer | acordeón grande con violines y chelos |
| S_Musica_madrid | Plaza Mayor | guitarra española, rasgueos, cajón, palmas, madera |
| S_Musica_japon | Japón | cuerdas pulsadas tipo koto, flauta de pico, tambor suave |
| S_Musica_taller | relojero | caja de música, tic-tac, chelo, clarinete, campana |
| S_Musica_puerto | El puerto de los cerros (Valparaíso) | vals porteño: guitarras en terceras, acordeón, bordoneo, arpa, pandero, palmas |
| S_Musica_china | China | violín chino (erhu), cítara, flauta, tambor en el UN |

S_Musica (la original) queda para el menú y los niveles sin versión propia.

**Volumen:** están a -16 LUFS; S_Musica está a -11,9. Para que suenen igual que S_Musica a .38, usar **.61**. No subir S_Musica.

**Sincronía:** el UN está en la muestra 0. Empezar con `Play(fmod(tiempo_de_la_simulación, 102.857143))` y repetirlo al reiniciar o tras una pausa. Si la diferencia pasa de 40 ms, volver a buscar la posición con un fundido de 50 ms. La simulación manda, nunca el audio. Marcar Looping y Virtualization Mode = Play When Silent.
`SetMusic(LevelId)` busca `S_Musica_<LevelId>`: comprobar que los ids sean cueva, abuela, paris, cielo1, cielo2, cielo3, madrid, japon, taller, china y puerto; si alguno difiere, renombrar el asset.

## Sonidos
Volumen = multiplicador de partida, por ajustar en el juego. C = 180/168 s. Variantes _1, _2...: al azar, tono ±4 %. Los que salen de una pieza van con atenuación por distancia (lleno a 4 m, cero a 25 m).

| Archivo | Cuándo | Volumen |
|---|---|---|
| S_Rasgueo_1..4 | Madrid, al ganar un punto (señal `W.toca`); número = jugador | .55 |
| S_Pandereta_1..2 | Madrid, al caer en una tarima; sumar a S_Aterrizaje | .22 |
| S_Toc_1..3 | Japón, cuando la caña empieza a subir: (t/C - fase) mod 4 pasa por `bajo` (1,6) | .45 |
| S_Agua (bucle, 24 compases) | Japón, ambiente | .07 |
| S_PataGato | Japón, cuando la pata empieza a subir: misma cuenta, caña PATA | .35 |
| S_Carpa_1..2 | Japón, cuando la carpa cambia de sentido | .20 |
| S_Sombrilla_Pliega / _Abre | París: pliega cuando b pasa por 0, abre cuando b pasa por `baja` (fórmula en escenarios/paris2/LEEME.md) | .22 |
| S_Boton_1..3 | Cielo, cuando una tecla o un botón se hunde (b pasa por 0) | .18 |
| S_Fuelle | Cielo, cuando un fuelle empieza a abrir | .24 |
| S_Pendulo_1..2 | Taller, cuando el péndulo pasa por el centro | .15 |
| S_Carro | Taller, cuando el carro arranca | .20 |
| S_Campana | Taller, al llegar a la meta, junto a S_Meta_taller | .35 |
| S_Papel_1..3 | China, al subir al lomo y luego cada 3 compases mientras se está encima | .28 |
| S_Tambor_1..2 | China, al caer en un farol volador; el tambor del UN ya va dentro de la música | .30 |
| S_Viento (bucle, 24 compases) | China, ambiente | .06 |
| S_Toldo_Abre_1..2 | Puerto, cuando el toldo empieza a abrir: (t/C - fase) mod 6 pasa por 0 | .28 |
| S_Toldo_Recoge_1..2 | Puerto, cuando empieza a recogerse: b pasa por abre + quieto | .28 |
| S_Funicular_Arranca | Puerto, cuando el carro arranca: (t/C - fase) mod 10 pasa por 2 y por 7 | .30 |
| S_Funicular_Llega | Puerto, cuando el carro se detiene: b pasa por 5 y por 0 | .35 |
| S_Bocina | Puerto, una vez, a los 4 compases de empezar | .20 |
| S_Gaviota_1..3 | Puerto, una al azar cada 10 a 25 s, desde el mar | .08 |
| S_Olas (bucle, 24 compases) | Puerto, ambiente | .06 |
| S_Puerta_Sube | Cueva, cuando la puerta de cera empieza a subir: b = (t/C - fase) mod 6 pasa por 2 | .24 |
| S_Puerta_Baja | Cueva, cuando empieza a bajar: b pasa por 5,5; el tope blando ya va dentro | .24 |
| S_Montacargas_Sube | Cueva, cuando el montacargas empieza a subir: b = (t/C - fase) mod 8 pasa por 3 | .20 |
| S_Montacargas_Baja | Cueva, cuando empieza a bajar: b pasa por 6,7 | .20 |
| S_Gota_1..3 | Cueva, una al azar cada 5 a 12 s, desde un punto al azar a 6-15 m | .10 |
| S_Cascada (bucle, 24 compases) | Cueva, desde el lugar de la cascada, con atenuación por distancia | .05 |
| S_Leccion | Cueva, al tocar un punto de control por primera vez; reemplaza a S_Control en este nivel | .35 |
| S_Tapa_1..3 | Cocina, cuando el vapor empieza a levantar una tapa: (t/C - fase) mod 2 pasa por 0 | .10 |
| S_Tostador | Cocina, cuando un pan empieza a subir: b = (t/C - fase) mod 8 pasa por 3 | .22 |
| S_Fosforos_Va | Cocina, cuando la caja empieza a avanzar: b = (t/C) mod 8 pasa por 2,2 | .24 |
| S_Fosforos_Vuelve | Cocina, cuando empieza a volver: b pasa por 6 | .24 |
| S_Tecla_1..4 | Cocina, cuando la tecla K1..K4 (UN, DOS, TRES, VALS) empieza a hundirse: (t/C - fase) mod 4 pasa por 2,5; número = tecla, sin cambiar el tono | .22 |
| S_Lluvia (bucle, 24 compases) | Cocina, ambiente | .05 |
| S_Tetera (bucle, 24 compases) | Cocina, desde la tetera, con atenuación por distancia | .05 |
| S_Meta_<lugar> | reemplaza a S_Meta; cielo sirve para los tres recorridos | .60 |

Agua, viento, olas, cascada, lluvia y tetera no pasan de .07: el dueño rechazó los ruidos continuos fuertes.

## Comprobado por programa (el dueño oyó y aprobó la versión 1; la 2 no la ha oído nadie)
- Duración exacta en las 11 piezas (96 compases) y repetición sin chasquido.
- La nota escrita de la melodía está entre las tres más fuertes de la mezcla en al menos 251 de 264 notas en cada pieza.
- Diferencia entre pasajes suaves y fuertes: de 2,0 a 4,5 dB antes; de 3 a 5 dB ahora, según la pieza.
- Con los volúmenes de la tabla, todos los sonidos cortos asoman sobre la música en su mejor banda (mediana de 5 a 25 dB). Agua, viento, olas y cascada quedan por debajo a propósito, y las gotas apenas asoman (3 a 6 dB). El clasificador no nombra la puerta, la cadena, las tapas, el tostador ni la caja de fósforos, y la lluvia solo la oye como agua: solo se comprobó su duración, tono y volumen.
- Volumen igual en las 11 (-16,0 LUFS), pico máximo .84.
- Un clasificador de sonidos (YAMNet) reconoce acordeón en París y cielo 2 y 3, guitarra acústica en Madrid, cuerdas pulsadas o cítara en Japón, y campanitas en el taller. Al erhu de China solo lo reconoce débilmente como cuerda frotada.
- El clasificador dejó de confundir el papel con petardos; ahora oye roce, impresora o rociado, pero no lo nombra papel con certeza.
- S_Gaviota es sintética y es lo más flojo: el clasificador solo la oye débilmente como animal salvaje o pájaro. Usarla muy baja, o quitarla si molesta. A S_Olas no la identifica como mar.
- Sin probar: en Unreal y en el juego empaquetado.

## Origen, licencia y declaración para Steam
Instrumentos: grabaciones reales de dominio público (CC0 1.0). Permiten vender el juego, sin pago ni crédito obligatorio.

| Banco | Versión usada | Se usó para |
|---|---|---|
| github.com/sgossner/VCSL | c1ea7bcc3c73 | arpa, dan tranh, campanillas, vibráfono, marimba, kalimba, glockenspiel, campanas, flauta de pico, cajón, palmas, maderas, tambores, trinquete, maraca (fósforos), tambor de océano |
| github.com/sgossner/VSCO-2-CE | 440300901dfe | contrabajo, violín, violines, chelos, flauta, clarinete, tuba (bocina), piano vertical, trompeta con sordina |
| github.com/freepats/spanish-classical-guitar | 6f4eb1b092ac | guitarra española |
| github.com/freepats/button-accordion-HN | d70d16456fd9 | acordeón Hohner |
| github.com/sfzinstruments/aliexpress-erhu | 6615047b2fd0 | erhu |
| github.com/Boyquotes/kenney-rpg-audio-for-godot (Kenney RPG Audio) | 22eb79bb843b | hojas de libro, telas, crujido, pestillo, clic y olla de metal (cadena) |

- El "koto" es un dan tranh real, cítara vietnamita de la misma familia, filtrado para que suene más oscuro. No escribir en la página de Steam que es un koto grabado.
- Hecho con IA: la melodía, los arreglos y el código que los toca (`codigo/`), escritos con Claude. No se usó ningún generador de audio con IA.
- Hecho por síntesis, con ese mismo código: gotas y tubo del toc, aire de telas y papel, viento, cascada, gotas de la cueva, lluvia, tetera, vapor, resorte del tostador, roce de la caja de fósforos, parte del agua y la púa de la caja de música.
- La carpeta del proyecto añade sola a cada WAV una etiqueta de procedencia (bloque C2PA, 5,8 KB) después del audio. No cambia el sonido. Si el importador de Unreal se quejara, avisar en el hilo de música.
- Texto para Steam: "La música y algunos efectos se compusieron y arreglaron con ayuda de IA (código escrito con Claude), a partir de grabaciones de instrumentos reales de dominio público."

## Rehacer
`pip install numpy scipy soundfile pyloudnorm`; clonar los seis bancos en BANCOS/<dueño>/<repo> con los nombres de carpeta que usa `instrumentos.py`; `BANCOS=/ruta python3 musica.py salida [lugar]` y `python3 sonidos.py salida`, y después `python3 sonidos_v2.py salida`, que rehace papel, carpas y sombrilla.
