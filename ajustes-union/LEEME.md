# ajustes-union: lo que apareció al revisar todo junto (26-dic)
Va al final, después de `volver-a-jugar`, con `git apply`. SIN COMPILAR en Unreal.
- `Sim::MoveWorldTo`: el parámetro tapaba el miembro `Time`; Unreal lo trata como error.
- Los puntos de medallas se cuentan al cargar y al guardar una marca, no unas 15 veces por cuadro.
- Los guiones de `Tests/guiones_interfaz` fallaban porque el menú tiene una opción más. Orden nueva `ir lugares|desafio|amigos|raton|ajustes`: abre la pantalla desde el menú sin contar teclas. Solo existe en compilaciones de prueba.
- Guion nuevo `volver.txt`: primer lugar, desafío, premios y fantasma. Usar `-RCSaveSlot=pruebavolver` y borrar esa partida antes.
- Las pruebas de carrera guardan una foto de la repetición (`carreraN_repeticionM.png`).

Probado sin el motor: cadena completa desde `b4361f8` sin conflictos; `Tests/extras` 79.516 comprobaciones y la prueba de interfaz 6.879, 0 fallas. Se revisó también el código en un solo archivo y con las opciones de demo y de versión final, con remedos de las clases de Unreal: eso no garantiza que compile.
