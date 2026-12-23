# Físicas, segunda auditoría (23-dic)
Seis arreglos en RCCore (RCSim, RCDuel). `fisicas.patch` se aplica con `patch -p1 -l` desde Source/CheesyDoesIt; RCCore/ es el resultado sobre interfaz + vals + idiomas.
1. La partida ya no queda abierta si alguien no juega: 15 s para los demás arcos tras el primer punto, y el empate en la meta se juega con un solo arco y solo entre los empatados.
2. Quien sale rodando del globo conserva su velocidad (solo el globo: en las placas del vals cambiaba el cielo 2, que ya está medido).
3. El pisotón ya no sube al ratón de golpe.
4. Un empujón no mete a nadie en una tarima.
5. Un techo que baja empuja hacia abajo, no de lado.
6. Dos que llegan a la vez: gana el arco el más cercano.
Tests/partidas.cpp acepta un tercer argumento: cuántos jugadores quietos.
Medido fuera de Unreal: 300 partidas normales terminan (con 4, la más larga pasó de 163 a 85 s); con 1 y 2 quietos, 0 de 60 sin terminar (antes, todas las de 3 y 4). Vigilante: 0 fallos. Sin ver en Unreal.
