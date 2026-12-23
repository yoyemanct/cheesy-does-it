# Retomar Cheesy Does It

Escrito el 23-12-2026, antes de apagar el PC unos 4 días. Reglas de trabajo: `Juego/CLAUDE.md`.

## Estado de cada parte
Todo está compilado, con commit y en GitHub (`main`). Medido en el motor, a 1080p en calidad Alta, con el recorrido automático y sin caídas. Vigilante: 0 fallos en todo.

| Parte | Estado | Tiempo | Fps (1 % peor) |
|---|---|---|---|
| 1 a 7: interfaz, sonido, París, cielos, idiomas, Plaza, física y ratón | Terminadas y en un paquete ya probado | | 90 a 102 en paquete |
| 8 carrera | Terminada | | 66 a 81 con 2, 3 y 4 vistas |
| 9 taller | Terminada | 38,48 s | 69 (64) |
| 10 gráficos | Terminada. La calidad automática llega como mucho a Alta | | |
| 11 cueva | Terminada | 42,23 s | 97 (93) |
| 12 puerto | Terminada | 45,58 s | 92 (83) |
| 13 medallas | Tiempos puestos en los diez lugares; falta mirar la pantalla de medallas | | |
| 14 Japón | Terminada | 41,74 s | 93 (86) |
| 15 China | Terminada | 32,67 s | 89 (74) |
| 16 abuela | Terminada | 45,59 s | 80 (77) |
| 17 carrera en los diez lugares | Terminada: una carrera de cuatro máquinas por lugar, llegan todas | | 66 a 76 con 4 vistas |

## Paquetes
- `F:\CheesyDoesIt\PaqueteFinal`: las 17 partes, código `b4361f8`. Se abrió 25 s, respondía y se cerró bien.
- `F:\CheesyDoesIt\PaqueteFinal_20261223_partes1a7`: el anterior, por si hay que volver.
- Paquete de pruebas del mismo código (con piloto), a 1080p: los seis lugares nuevos llegan a la meta sin caídas y con vigilante 0. Fps (1 % peor): cueva 131 (122), Japón 94 (89), China 91 (85), puerto 91 (79), abuela 76 (63), taller 74 (69). Una carrera en París con 4 vistas: llegan los cuatro, 86 (52), vigilante 0. Los tirones de unos 0,3 s del registro coinciden con las fotos que toma la prueba. Queda uno sin foto: abuela a los 1,49 s, 0,16 s, probablemente por la lista de shaders vieja.
- No se repitieron en este paquete: París, los cielos y la Plaza en solitario, ni el recorrido de menús.
## Primer paso al volver
0. Integrar de la rama `entrada`, en este orden y un commit por cada una: `revision-1`, `demo`, `pulido-1` (cada una con su LEEME.md; ensayado desde cero, entran limpias, sin compilar). Hacerlo antes de rehacer la lista de shaders: así esa lista y el paquete ya salen con ella.
1. `git status` en `F:\CheesyDoesIt\Juego` (debe salir limpio) y `Tests\un_unreal.ps1`.
2. `Tests\grabar_shaders.ps1`: hace un paquete de pruebas, juega todos los lugares y rehace la lista de shaders. La lista actual solo conoce las partes 1 a 7, así que la primera vez que se entre a un lugar nuevo puede haber tirones. Los guiones de los seis lugares nuevos ya están en `Tests\guiones_shaders`. El script espera 400 s por prueba: con doce guiones no alcanza, hay que subirlo a unos 900.
3. Paquete final con `Tests\empaquetar.ps1 -Destino <carpeta nueva>`, probarlo y recién entonces cambiarlo por `PaqueteFinal`, sin borrar el anterior.

## Pulido pendiente
- Tirón de 0,11 a 0,17 s en el atajo de París (t=27,5 s, z=-93,5), solo en el paquete y casi siempre una vez. Descartados: sonido, texturas, shaders y carga en segundo plano. Falta mirar las páginas de sombra virtual.
- Pausa de 0,2 s cuando sale la pantalla final de la Plaza.
- Taller y París con 3 o 4 vistas: la luz se retocó (`trellenosin` 0,7 y `rellenosin` 7) ; París se vio bien en el paquete y falta mirar el taller.
- La demo de Steam está preparada en `entrada/demo` (parte 18), sin compilar.
- Medir y fotografiar Baja, Media y Épica. En Baja no hay Lumen: mirar la cocina y el taller, y la niebla de la cueva.
- Aurora: el ruido ya cierra en círculo. En la foto de comparación no se ve costura; falta mirar el cielo hacia atrás.

## Sin probar
- Personas, mandos reales y cómo suenan los audios nuevos.
- Otra tarjeta gráfica o un PC más lento.

## Cosas que costó encontrar
- **Cueva negra:** con la oclusión del material a cero, Unreal apaga también el brillo pintado cercano. Se arregla con `AmbientOcclusionStaticFraction` a 0.
- **Rivales perdidos tras caerse:** los avisos de cada ratón se vacían después de que el rival los lee, no antes (`RCRaceActor::Step`).
- **Pantalla dividida:** Lumen solo funciona con una o dos vistas. Con más, `ARCEnvironment::MatchLumen` cambia el relleno y apaga `r.DistanceFieldAO`.
- **`-RCMedirPC`** guarda la calidad que elige en `Saved\Config\WindowsEditor\GameUserSettings.ini` y cambia las medidas siguientes.

## Copias
- Material de cada parte: rama `entrada`, copia en `F:\CheesyDoesIt\_respaldo\entrada_v9`.
- Publicar: `python -I F:\CheesyDoesIt\_respaldo\publicar.py "<mensaje>"`. Nunca `--force` ni el historial original.
