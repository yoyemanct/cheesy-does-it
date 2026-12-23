// Lo que se mueve al compás del vals y solo es dibujo: notas, gramófono, acordeones gigantes, metrónomos y tela del fuelle.
// C++ puro, sin nada de Unreal. Mismos ejes y metros que RCSim. El tiempo es el de la simulación (Sim::T).
#pragma once

#include <vector>

#include "RCCore/RCRig.h"

namespace rc
{
	struct Pose
	{
		Vec3 Pos;
		Quat Rot;
		Vec3 Scale{1, 1, 1};
	};

	// un objeto grande del fondo: posición, tamaño y giro sobre el eje vertical
	struct Place { double X = 0, Y = 0, Z = 0, S = 1, Yaw = 0; };

	// UN, dos, tres: 1 en el primer pulso del compás y 0.45 en los otros dos
	double Pulse(double Time, double Beat);

	// sombrilla que se cierra: desplazamiento y escala de la tela según lo hundido que esté su disco (0 a 1)
	Pose Umbrella(double Sunk);

	constexpr int NoteCount = 14;
	Pose Note(int Index, double Time, double Beat);

	// coloca una pieza colgada de Parent, que debe tener escala uniforme
	Pose Attach(const Pose& Parent, const Vec3& Pos, const Vec3& Euler, const Vec3& Scale = {1, 1, 1});
	Pose At(const Place& Where);

	// 0 caja de botones, 1 caja de teclas, 2 en adelante las costillas (pares de latón, impares de tela)
	constexpr int AccordionRibs = 13;
	std::vector<Pose> Accordion(const Place& Where, double Time, double Beat);

	// 0 cuerpo, 1 aguja: un vaivén cada dos compases, sirve de reloj a teclas y botones
	std::vector<Pose> Metronome(const Place& Where, double Time, double Beat);

	// tela entre dos placas del fuelle: Back es el borde delantero de la placa de atrás; Front, el trasero de la de adelante
	Pose Cloth(double X, double Y, double Back, double Front);
}
