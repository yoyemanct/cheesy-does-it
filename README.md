# Cheesy Does It en Unreal Engine 5.9

Versión para Windows y Steam del prototipo. Todo el juego está en C++: no hay que crear mapas, Blueprints ni menús a mano.

**Estado:** la física en C++ está probada contra el prototipo. La parte que usa Unreal todavía no se ha compilado, porque el equipo donde se escribió no tiene Unreal. La primera compilación puede mostrar errores: copia el texto completo y pásamelo.

## 1. Qué instalar

1. **Unreal Engine 5.9**, desde el Epic Games Launcher (pestaña Unreal Engine > Biblioteca).
2. **Visual Studio 2026 Community**, versión 18.0 o posterior (es gratis para una persona sola). También sirve Visual Studio 2022, desde la 17.14.

En el instalador de Visual Studio marca estas **cargas de trabajo**:

- Desarrollo para el escritorio con C++ (*Desktop development with C++*)
- Desarrollo de escritorio de .NET (*.NET desktop development*)
- Desarrollo de la interfaz de usuario de aplicaciones multiplataforma de .NET (*.NET Multi-platform App UI development*)
- Desarrollo de juegos con C++ (*Game development with C++*)

Dentro de *Desarrollo de juegos con C++*, a la derecha, marca:

- Herramientas de generación de perfiles de C++
- C++ AddressSanitizer
- Windows 11 SDK 10.0.26100 (el mínimo es 10.0.22621)
- Instalador de Unreal Engine

**Compilador:** Epic recomienda MSVC 14.50 (14.50.35723 o posterior) y avisa que **el 14.51 no funciona**. Si tu Visual Studio 2026 es 18.10 o posterior, ve a *Componentes individuales*, busca `14.50` y agrega la versión LTSC para x64/x86. Su identificador es `Microsoft.VisualStudio.Component.VC.14.50.18.0.x86.x64`.

Fuente: [guía de Epic para Visual Studio](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine), consultada el 22 de diciembre de 2026.

## 2. Abrir el proyecto

1. Copia la carpeta `CheesyDoesIt` completa a una ruta corta y sin tildes, por ejemplo `C:\Juegos\CheesyDoesIt`.
2. Haz doble clic en `CheesyDoesIt.uproject`.
3. Unreal dirá que falta el módulo `CheesyDoesIt` y ofrecerá compilarlo. Responde **Sí**.

Si falla, compila desde Visual Studio para ver el error:

1. Clic derecho en `CheesyDoesIt.uproject` > **Generate Visual Studio project files**. En Windows 11 puede estar en *Mostrar más opciones*.
2. Abre la solución que aparece en la carpeta.
3. Arriba elige **Development Editor** y **Win64**.
4. Menú **Compilar > Compilar solución**. Si hay errores, copia el texto de la ventana *Salida*.

## 3. Importar las mallas

Hazlo una vez, y de nuevo solo si cambian los archivos de `SourceAssets`.

1. En el editor: **Tools > Execute Python Script...**
2. Elige `Content/Python/import_assets.py`.
3. Espera a que termine y mira **Window > Output Log**. Al final debe decir `all assets present and verified`.
4. **File > Save All**.

Puedes jugar antes de importar: el juego usa cubos, cilindros y esferas donde falta una malla, y lo anota en el registro.

## 4. Jugar en el editor

Pulsa **Play**. El mapa abierto debe ser el vacío (`Entry`), que ya viene elegido. Es normal que se vea negro hasta pulsar Play.

| Acción | Teclado | Mando |
|---|---|---|
| Rodar | W o flecha arriba | Gatillo derecho o stick izquierdo |
| Frenar y volver | S o flecha abajo | Gatillo izquierdo o stick izquierdo |
| Girar | A y D, o flechas | Stick izquierdo |
| Equilibrio | Q y E | LB y RB |
| Saltar (mantener y soltar) | Espacio | A |
| Cambiar distancia de cámara | C | Y |
| Girar la cámara | Arrastrar con el botón izquierdo | Stick derecho |
| Volver al último control | F | X |
| Empezar de nuevo | R | View |
| Pausa | P o Esc | Menu |

Dentro del editor, Esc detiene la partida; usa P para la pausa.

## 5. Empaquetar para Windows

1. En la barra superior: **Platforms > Windows > Package Project**.
2. Elige una carpeta de salida. La primera vez tarda bastante.
3. Abre `CheesyDoesIt.exe` en esa carpeta.

El proyecto está en configuración **Shipping**, la que se sube a Steam. Para buscar un fallo, elige **Development** en **Platforms > Windows > Binary Configuration**: esa versión escribe un registro en `Saved/Logs`.

Prueba siempre el juego empaquetado, no solo el editor: niveles, menús, sonido, guardado y mallas. Todavía falta conectar Steamworks (logros, nube, superposición).

## 6. Añadir sonidos

Arrastra los archivos WAV a una carpeta `Audio` dentro de Content, con estos nombres. El juego los usa sin cambiar código, y lo que falte queda en silencio.

`S_Carga`, `S_Salto`, `S_Aterrizaje`, `S_Golpe`, `S_Caida`, `S_Porrazo`, `S_Vacio`, `S_Quesito`, `S_Control`, `S_Meta`

En bucle: `S_Rodar`, `S_Musica_nubes`, `S_Musica_cocina`. En estos tres marca **Looping** y pon **Virtualization Mode** en **Play When Silent**.

## 7. Cómo está organizado

| Carpeta | Qué hay |
|---|---|
| `Source/CheesyDoesIt/RCCore` | Física, pose del ratón y cámara. C++ puro, sin Unreal |
| `Source/CheesyDoesIt/RCGame` | Partida, nivel, jugador, luces, partículas, sonido y guardado |
| `Source/CheesyDoesIt/RCUI` | Menús y marcador |
| `Content/Data` | Niveles y medidas del ratón, en JSON |
| `SourceAssets` | Mallas originales en .glb |
| `Tests` | Comparación de la física con el prototipo |

Los textos usan `NSLOCTEXT` en español. Para el inglés: **Tools > Localization Dashboard**, idioma nativo español, reunir textos y agregar inglés.

Para repetir la prueba de física (Linux o WSL, con node y g++):

```
Tests/run.sh <carpeta del prototipo> <ruta a three.cjs, versión 0.180>
```

El prototipo es la referencia: si cambias la física, cambia las dos versiones o deja de usar la prueba.
