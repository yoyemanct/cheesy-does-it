# Interfaz final para Unreal 5.9: SIN COMPILAR EN UNREAL
Reemplaza RCUI entero. Diseño: ../final/LEEME.md. Nada de esto se ha abierto en el motor.

## Idiomas (entrega del 23-dic, 2ª): español e inglés
**Orden:** interfaz (juego.patch), vals-entrega, y encima `idiomas.patch`. El RCUI de esta carpeta ya es el de idiomas y necesita ese parche (ChooseLanguage). Todo junto y en orden: ../codigo-con-idiomas/CheesyDoesIt; comparar contra esa carpeta es lo más fácil.
- `Content/UI/Textos/textos.tsv`: una fila por texto y una columna por idioma, con notas para quien traduce. Se abre en cualquier hoja de cálculo; guardar como TSV en UTF-8. Un idioma aparece en Ajustes solo cuando tiene todas las filas.
- Elegí tabla propia y no la localización de Unreal: cambia en marcha, se prueba fuera del motor y no agrega pasos al empaquetado.
- Texto nuevo del juego: `RCTEXT("Clave", "español")` y una fila en la tabla. No usar NSLOCTEXT: no se traduciría.
- Primera vez: idioma del sistema; si no es español ni inglés, inglés. Se cambia en Ajustes > Juego.
- Dibujos con texto (etiquetas): UI/<idioma>/. `node Tests/etiquetas.cjs Tests/arte.js Content/UI pt` los hace para otro idioma.
- Portugués: basta con llenar la columna `pt`, y poner en LetraTitulo, LetraNegrita y LetraTexto las mismas letras del español (tienen todos sus signos).
- Japonés y chino: letras OFL en ../letras-futuras (no van en el paquete todavía, 40 MB). Copiar a UI/Fonts, con su licencia a UI/Licencias, y nombrarlas en la tabla. Los párrafos ya se cortan entre letras. Probado con textos inventados de ancho completo, no con traducciones.
- `Asistido` ahora se llama **Relajado** (en inglés, Relaxed) y sigue siendo el valor inicial. Mismo código de antes; solo cambia el nombre.
- Lugares nuevos: cielo1, cielo2 y cielo3, con nombre, dificultad 3, 4 y 5, foto y etiqueta. Fotos del prototipo.
- Pendiente fuera de la interfaz: el cartel «META» está dibujado en las mallas de los lugares y no se traduce. Mejor una bandera a cuadros sin letras.
- El inglés lo escribí yo; conviene que lo lea alguien nativo antes de vender.

## Cómo está hecho y por qué
RCUI/Core es C++ puro, como RCSim: recibe datos y entrega una lista de dibujos. SRCRoot la pinta con Slate. Se eligió en vez de un árbol de widgets porque así se prueba y se fotografía fuera del motor, y usa pocas funciones de Slate.
Comprobado (Tests/run_ui.sh): 1165 comprobaciones sin fallas (recorrido completo con teclas, clics, sala de amigos, avance, medallas; ningún texto fuera de la pantalla en 1920x1080, 21:9, 16:10 y con textos 30 % más largos). SRCRoot y RCUIAssets pasan revisión de tipos contra un motor simulado que escribí yo (Tests/motor-simulado): atrapa errores míos, no diferencias con el motor real.
Las fotos/ se pintan en un navegador desde la misma lista de dibujos, sobre fondos del prototipo. Tiempos y récords de ejemplo.

## Instalar (en este orden)
1. Commit de lo que haya. Borrar RCUI/RCStyle.* y RCUI/SRCMeters.*; copiar Source/CheesyDoesIt/RCUI encima.
2. `patch -p1 < juego.patch` dentro de Source/CheesyDoesIt. Hecho sobre aa1a725 (codigo-actual) y entra sin rechazos ni ajustes. Toca RCGameMode, RCDuelActor, RCDuelInput, RCPawn, RCSaveGame y RCRig; agrega RCGame/RCMenuScene. No cambia Build.cs. El resultado completo está en ../codigo-con-interfaz/CheesyDoesIt, por si es más fácil comparar.
3. Copiar Content/UI (letras TTF y PNG sueltos; se leen en marcha, no se importan). Si el editor ofrece importarlos, decir que no.
4. Config/DefaultGame.ini, en [/Script/UnrealEd.ProjectPackagingSettings]: `+DirectoriesToAlwaysStageAsUFS=(Path="UI")`. Sin esto, el paquete sale sin letras ni imágenes.
5. Escena del menú: copiar SourceAssets/*.glb y manifest_menu.json, `python unir_manifest_menu.py <proyecto>`, y en el editor `py import_assets.py`. Copiar Content/Data/menu_escena.json. Sin esto el juego compila igual y el menú usa la salida del nivel, como hoy.
6. Compilar.

## Qué mirar primero
- **Grosor de los arcos** (medidor y anillo): Slate no documenta si el grosor va en píxeles de pantalla. Comparar con fotos/partida.jpg a 1920x1080 y a 1280x720. Si a 1280 salen finos o gruesos, quitar `* Scale * AllottedGeometry.Scale` en SRCRoot::OnPaint.
- Postales laterales giradas 4° hacia fuera y etiqueta girada 9° (fotos/lugares.jpg). Si giran al revés o se separan, el error está en el pivote de OnPaint.
- `FImageUtils::ImportFileAsTexture2D` en el PAQUETE, no solo en el editor. Si falla, el registro dice «[Interfaz] Falta la imagen».
- PauseTest (-RCPauseAt): Enter en la pausa debe seguir jugando. La opción se elige al SOLTAR la tecla.
- Dos mandos en «Con amigos»: cada uno debe traer un GetInputDeviceId distinto.
- fps con la interfaz puesta: hasta unos 180 dibujos en 8 capas (Lugares) y unos 50 en partida. La lista se arma cada cuadro.

## Qué hace el parche
- `RCNames::LevelShown`: nubes y cocina del prototipo no salen; con -RCTodos sí. Un nivel nuevo aparece solo al añadirlo a RCNames; si su id está en el catálogo (cueva, paris, cocina, relojero, japon, china, cielo1 a cielo3, noche), trae nombre, texto, dificultad, postal y etiqueta. OJO: la cocina nueva necesita quitar «cocina» de LevelShown o usar otro id.
- Guarda quesitos por nivel, medidor, temblor y consejos. Partidas guardadas viejas siguen sirviendo.

## «Con amigos», conectado
- StartFriends guarda el ratón y el control de cada lugar y llama a StartDuel. FRCDuelInput::Assign reparte: mitad izquierda o derecha del teclado, mando por id, o la máquina. Si solo una persona usa el teclado, le sirven las dos mitades.
- La revancha es StartRun y conserva el reparto. `-RCDuel` sigue con el reparto automático de siempre.
- «x2» va por jugador, como en las reglas. Cuarto ratón, Cacao, también disponible en el garaje (blanco teñido; no tiene malla propia).
- Con partida activa, el foco va a todos los usuarios: cualquier mando maneja la pausa y el final.
- Un mando que nadie eligió y aprieta A en plena partida toma el lugar de una máquina. Ya era así.
- Comprobado fuera del motor: Tests/controles (reparto de teclado y mandos, 0 fallas) y tipos contra motores simulados.

## Escena del menú (París)
- Se ve solo con Mode == Menu y el nivel París elegido; en los demás lugares el menú muestra su salida. Diseño: ../menu-escena/menu-antes-despues.jpg.
- Ancla del ratón (metros, ejes del prototipo): x -60, y 6, z 205; giro 2.405 rad; vaivén 0.08. Van en menu_escena.json. No cambia la física: al jugar, NewRun devuelve al ratón a la salida.
- La cámara ahora GIRA para dejar el hueco de las opciones; antes se corría de lado. Vale también para el garaje.
- Ventanas y bombillas laten con M_RC_Luz, que llega con vals-entrega. Sin ese material, quedan fijas.
- No llevé las dos capas de bruma del prototipo: M_RC_Bruma no se apaga en los bordes. París 2 ya trae la suya. Mirar si hace falta.
- Mirar primero: que el ratón quede en el centro del hueco derecho y la torre entera; que las casas no aparezcan al jugar; que las alas de las palomas estén bien puestas (una va espejada).

## Orden con vals-entrega
Primero la interfaz. nucleo.patch entra limpio después. A vals-entrega/parches/juego.patch ya le fallaban 6 bloques sobre aa1a725 sin la interfaz; con ella son 8. Conviene rehacerlo sobre ../codigo-con-interfaz.

## Provisional o sin hacer
- Medallas de París (oro 60, plata 72, bronce 90) salen de partidas del robot: RCMedals en SRCRoot.cpp. Con París 2 hay que medir otra vez. Los demás lugares no tienen medallas y no se muestran.
- Las postales de cueva, París y relojero son capturas del prototipo; las demás, dibujos. Cambiar Foto_<id>.png (1035x774) y FotoS_<id>.png (720x420) por capturas de Unreal.
- No hay diferencia con el récord por control (no se guardan parciales) ni vibración o tamaño de letra: no existen en el código.
- Relajado/Real no se ofrece en la pausa porque reinicia la partida.
