# Interfaz final para Unreal 5.9: SIN COMPILAR EN UNREAL
Reemplaza RCUI entero. Diseño: ../final/LEEME.md. Nada de esto se ha abierto en el motor.

## Cómo está hecho y por qué
RCUI/Core es C++ puro, como RCSim: recibe datos y entrega una lista de dibujos. SRCRoot la pinta con Slate. Se eligió en vez de un árbol de widgets porque así se prueba y se fotografía fuera del motor, y usa pocas funciones de Slate.
Comprobado (Tests/run_ui.sh): 150 comprobaciones sin fallas (recorrido completo con teclas, clics, sala de amigos, avance, medallas; ningún texto fuera de la pantalla en 1920x1080, 21:9, 16:10 y con textos 30 % más largos). SRCRoot y RCUIAssets pasan revisión de tipos contra un motor simulado que escribí yo (Tests/motor-simulado): atrapa errores míos, no diferencias con el motor real.
Las fotos/ se pintan en un navegador desde la misma lista de dibujos, sobre fondos del prototipo. Tiempos y récords de ejemplo.

## Instalar (en este orden)
1. Commit de lo que haya. Borrar RCUI/RCStyle.* y RCUI/SRCMeters.*; copiar Source/CheesyDoesIt/RCUI encima.
2. `patch -p1 < juego.patch` dentro de Source/CheesyDoesIt. Se hizo sobre codigo-actual/copia-anterior: si algo no entra, son bloques cortos (busca INTERFAZ). Toca RCGameMode.h/.cpp y RCSaveGame.h. No cambia Build.cs.
3. Copiar Content/UI (letras TTF y PNG sueltos; se leen en marcha, no se importan). Si el editor ofrece importarlos, decir que no.
4. Config/DefaultGame.ini, en [/Script/UnrealEd.ProjectPackagingSettings]: `+DirectoriesToAlwaysStageAsUFS=(Path="UI")`. Sin esto, el paquete sale sin letras ni imágenes.
5. Compilar.

## Qué mirar primero
- **Grosor de los arcos** (medidor y anillo): Slate no documenta si el grosor va en píxeles de pantalla. Comparar con fotos/partida.jpg a 1920x1080 y a 1280x720. Si a 1280 salen finos o gruesos, quitar `* Scale * AllottedGeometry.Scale` en SRCRoot::OnPaint.
- Postales laterales giradas 4° hacia fuera y etiqueta girada 9° (fotos/lugares.jpg). Si giran al revés o se separan, el error está en el pivote de OnPaint.
- `FImageUtils::ImportFileAsTexture2D` en el PAQUETE, no solo en el editor. Si falla, el registro dice «[Interfaz] Falta la imagen».
- PauseTest (-RCPauseAt): Enter en la pausa debe seguir jugando. La opción se elige al SOLTAR la tecla.
- Dos mandos en «Con amigos»: cada uno debe traer un GetInputDeviceId distinto.
- fps con la interfaz puesta: hasta unos 180 dibujos en 8 capas (Lugares) y unos 50 en partida. La lista se arma cada cuadro.

## Qué hace el parche
- `RCNames::LevelShown`: nubes y cocina del prototipo no salen; con -RCTodos sí. Un nivel nuevo aparece solo al añadirlo a RCNames; si su id está en el catálogo (cueva, paris, cocina, relojero, japon, china, cielo, noche; con número final también), trae nombre, texto, dificultad, postal y etiqueta. OJO: la cocina nueva necesita quitar «cocina» de LevelShown o usar otro id.
- Guarda quesitos por nivel, medidor, temblor y consejos. Partidas guardadas viejas siguen sirviendo.
- Ganchos de «Con amigos», apagados: HasFriends, HasBots, StartFriends, Rematch, FillDuel. Con HasFriends() falso el menú no lo muestra.

## Conectar «Con amigos»
- HasFriends() verdadero; HasBots() solo si la máquina juega de verdad.
- StartFriends(Line): un asiento por jugador, en orden. Device: -1 = A, D y Espacio; -2 = flechas y Enter; 0 o más = id del mando; State Free = máquina. Mouse = índice de ratón. Hace falta el cuarto ratón (Cacao) en RCNames::MouseCount; Raton_3.png ya está.
- FillDuel: bActive verdadero en partida, pausa y final; Players con nombre, puntos y Pin (fracción de pantalla sobre la cabeza); Target = Rules.Target; Winner, bDone; bDouble cuando el próximo punto vale doble. Al terminar, SetMode(End). ToMenu debe apagar bActive. Rematch reinicia y pasa a Play.
- Si ya agregaste un menú o marcador propio en RCUI, este lo reemplaza.

## Provisional o sin hacer
- Medallas de París (oro 60, plata 72, bronce 90) salen de partidas del robot: RCMedals en SRCRoot.cpp. Con París 2 hay que medir otra vez. Los demás lugares no tienen medallas y no se muestran.
- Las postales de cueva, París y relojero son capturas del prototipo; las demás, dibujos. Cambiar Foto_<id>.png (1035x774) y FotoS_<id>.png (720x420) por capturas de Unreal.
- No hay diferencia con el récord por control (no se guardan parciales) ni idioma, vibración o tamaño de letra: no existen en el código.
- Asistido/Real no se ofrece en la pausa porque reinicia la partida.
