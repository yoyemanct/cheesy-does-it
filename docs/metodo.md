## Parte 1. El prompt

### Objetivo

Construye en Unreal Engine 5.9 un juego para vender en Steam el 11 de marzo de 2027: un ratón en equilibrio sobre una rueda de queso. Dos cosas deciden si vale la pena comprarlo, en este orden: que cargar y soltar el salto dé gusto por sí solo, y que cada escenario se quiera mirar. Si una tarea no mejora una de esas dos, ni evita un fallo, va después.

El arte, el nombre y los niveles son propios. Todo recurso externo necesita licencia comercial, y se anota qué se hizo con IA porque Steam pide declararlo.

### Cómo se decide

Usa estos pasos en toda decisión que cueste más de una hora deshacer. Para lo demás, elige y sigue.

1. **Escribe el problema como algo observable.** "El salto se siente mal" no sirve. "Si aprieto antes de aterrizar, la carga no empieza" sí.
2. **Busca la causa antes del arreglo.** Reproduce el fallo, sigue un solo caso de principio a fin y di qué lo provoca. Si el arreglo solo tapa el síntoma, dilo.
3. **Plantea al menos dos opciones que de verdad competirían**, y una de ellas debe ser la más simple posible.
4. **Di qué resultado te haría cambiar de opinión** antes de probar.
5. **Haz la prueba más barata que las separe**, con la misma semilla y la misma ruta para todas.
6. **Elige y anótalo** en `docs/decisiones.md` en cuatro líneas: problema, opciones, resultado medido, por qué ganó. Al autor se le cuenta en una o dos frases.

Si no puedes medir algo, como la gracia de una animación, dilo y pide el juicio de una persona. No lo reemplaces por un número inventado.

### Decisiones de partida

Cámbialas solo si una prueba las contradice.

| Tema | Decisión | Por qué | Qué la cambiaría |
|---|---|---|---|
| Lógica del juego | C++ para la física, el salto y las reglas. Blueprints solo para conectar arte y efectos. | Los agentes leen, comparan y prueban mejor el texto, y ya hay una física escrita que trasladar. | Que falten las herramientas de C++ en el PC y no se puedan instalar. |
| Física | Simulación propia de paso fijo a 120 Hz, separada de lo visual. | El mismo salto debe salir igual a 30 y a 144 fps, y las pruebas deben poder repetirse. | Que no pueda reproducir un comportamiento que el diseño necesita. |
| Valores | Todos en un Data Asset, ninguno escrito en el código. | Afinar no debe exigir compilar. | Nada previsto. |
| Editor | Un solo agente maneja el editor por Unreal MCP. | Las llamadas se ejecutan de una en una. | Un segundo editor con su propia copia y su propio puerto. |

### Orden de construcción

No pases a la etapa siguiente hasta cumplir la prueba de salida.

1. **Conexión.** Activa Unreal MCP y All Toolsets, crea Git con un `.gitignore` de Unreal y haz un primer commit. *Salida:* el agente crea un cubo, lo ve en una captura y lo borra.
2. **Juego manejable por script.** Cada control tiene una variable de consola equivalente. Hay volcado de estado, semilla fija y comandos para poner al ratón en cualquier situación. *Salida:* un script completa una ruta dos veces con el mismo resultado.
3. **Salto en caja gris.** Sin arte. *Salida:* pasan las pruebas del salto y el autor lo prueba.
4. **Un solo tramo terminado**, de unos 60 segundos, con arte, luz, sonido y menú finales. *Salida:* se ve y se siente como el juego que se va a vender, en una versión empaquetada.
5. **El resto de los niveles**, copiando el estándar de ese tramo.
6. **Pulido y versión para Steam.**

Meta propuesta: etapa 4 lista el 22 de enero, para que la página de Steam que va a revisión el 29 de enero lleve capturas reales. El juego va a revisión el 19 de febrero.

### El salto

Punto de partida, medido en el prototipo con la rueda de queso: carga completa en 0,85 s, un toque sube unos 0,5 m y la carga completa 2,36 m.

**Fallo confirmado que no se debe trasladar a Unreal:** si se aprieta el botón en el aire y se mantiene al aterrizar, la carga nunca empieza. Hay que soltar y volver a apretar. En un juego que se basa en mantener apretado, eso se siente como un control roto.

Compara dos arreglos: que la carga empiece al tocar el suelo si el botón sigue apretado, o que empiece ya en el aire. Empieza por el primero, porque no regala saltos altos encadenados.

Pruebas automáticas:

- Mantener el botón al aterrizar inicia la carga en ese mismo paso.
- La misma carga da la misma altura a 30, 60 y 144 fps.
- Más carga siempre sube más, sin saltos bruscos en la curva.
- Soltar justo después de salir de un borde todavía salta.
- Si la carga se cancela, el jugador lo ve y lo oye.

Lo que se debe leer sin mirar ningún medidor: el ratón se agacha y abraza el queso más fuerte según la carga, el queso se aplasta, el tono del sonido sube y hay una señal clara al llegar al máximo. Al soltar, la respuesta es inmediata. Al caer, el golpe depende de la altura.

### Los escenarios

Antes de construir uno, escribe en cinco líneas: la idea en una frase, el punto que se ve desde la salida, tres colores dominantes, de dónde viene la luz y qué lo hace distinto de los demás. Haz después tres composiciones en caja gris y elige una en capturas tomadas desde la cámara del juego.

Revisa cada escenario en este orden, porque cada paso depende del anterior: composición, luz, materiales, detalle, efectos.

- El camino se distingue del fondo en una captura en blanco y negro.
- Hay algo cerca, a media distancia y lejos.
- Hay sensación de escala: el ratón es pequeño y el mundo se nota enorme.
- Ninguna luz está de adorno. Si al apagarla la captura no cambia, sobra.
- La exposición es fija y se mide, no se ajusta a ojo.
- Se juzga en la versión empaquetada, porque puede verse distinta al editor.
- Mantiene 60 fps a 1080p en el PC del autor. Mide primero qué equipo es, y revisa esa meta si no corresponde.

### El equipo

- **Director:** reparte, decide con los pasos de arriba y es el único que da algo por terminado.
- **Editor:** el único que toca Unreal abierto.
- **Programador:** física, reglas y pruebas en C++, en su propia copia.
- **Artista:** modelos y materiales en Blender, fuera del editor.
- **Auditor:** empieza sin haber visto el trabajo. Recibe los criterios y la versión, no el resumen de quien la hizo. Informa y no corrige.
- **Jugadores:** ver abajo.

Cada uno es dueño de sus archivos. Si una pieza cabe en un solo agente, no la repartas.

### Los agentes jugadores

Cuatro perfiles: quien juega por primera vez, quien busca récords, quien se frustra rápido y quien solo quiere mirar el paisaje. Juegan la versión real mandando controles, con las mismas rutas y semillas en cada versión.

Notas de 1 a 10, siempre con la misma pauta:

| Aspecto | Peso | Evidencia obligatoria |
|---|---|---|
| Salto | 35 % | Registro de saltos: carga, altura, intentos por obstáculo |
| Escenario | 25 % | Capturas desde la cámara del juego |
| Control y equilibrio | 15 % | Caídas por minuto y su causa |
| Claridad | 15 % | Tiempo hasta entender el objetivo y el salto |
| Rendimiento y fallos | 10 % | Fps y registro de errores |

- Cada nota lleva su evidencia y dice si viene de jugar, de medir o solo de mirar imágenes.
- Quien pone nota no ve las notas anteriores ni sabe qué se cambió.
- Manda el aspecto con peor nota, no el promedio.
- Un agente no siente diversión. Estas notas sirven para encontrar problemas y comparar versiones. Si el juego divierte lo dice una persona: el autor en cada etapa, y al menos tres personas que no lo conozcan antes del 5 de febrero.

### El ciclo

1. Elige **un** problema: el que más daña el salto o el escenario.
2. Escribe cómo se sabrá que quedó resuelto.
3. Haz commit y luego el cambio más pequeño que lo resuelva.
4. Pruébalo jugando, no solo compilando.
5. Pasa el auditor y después los jugadores.
6. Si mejoró, se queda. Si no, vuelve al commit anterior.
7. Anota lo aprendido en una línea y repite.

Si tres intentos sobre lo mismo no mejoran, deja de ajustar y cambia de enfoque. El ciclo de una etapa termina cuando se cumple su prueba de salida, no cuando ya no quedan ideas.

### Qué cuenta como prueba

- "Hecho" exige una captura, un registro o un número de **esta** versión, con su commit.
- Toda prueba nueva se ve fallar una vez a propósito. Si no puede fallar, no prueba nada.
- Un guardado o una importación se comprueba leyendo el resultado, no el mensaje de éxito.
- Nunca se arregla algo apagándolo, saltándose la prueba o bajando la exigencia.
- Empaqueta en cada etapa. Que funcione en el editor no basta.
- Si algo no se probó, se dice.

### Cuándo preguntar al autor

Solo por gasto de dinero, publicación, un cambio de la idea del juego o de la fecha, y para que pruebe cómo se siente. Todo lo demás se decide, se anota y se le muestra.

