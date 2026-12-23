// Vigilante de la física, solo para pruebas: avisa si un ratón flota, atraviesa algo o se dibuja donde no está.
// C++ puro como RCSim; lo usan el motor (guiones, vistas y partidas) y Tests/vigilar.cpp.
#pragma once

#include "RCCore/RCSim.h"

namespace rc
{
	class Watch
	{
	public:
		// Después de cada paso. FirstEvent = cuántos eventos había antes; bPushed = otro ratón lo lanzó o rebotó en él
		void Step(Sim& S, size_t FirstEvent, bool bPushed = false);
		// Solo la postura: apoyado sobre algo que existe ahora, fuera de los sólidos y no hundido bajo el nivel
		void Pose(Sim& S);
		// Dónde se dibuja la rueda frente a dónde está
		void Drawn(const Sim& S, double X, double Y, double Z);
		// Las piezas que reaccionan no pueden pasar de su velocidad máxima: lo harían si varios ratones las mueven en el mismo paso
		void Movers(const World& W, double Dt);
		std::string Report() const;

		long Steps = 0, Floating = 0, Inside = 0, Rising = 0, Sunk = 0, Apart = 0, Fast = 0;
		double WorstGap = 0, WorstDepth = 0, WorstApart = 0;
		std::string First;
		long Bad() const { return Floating + Inside + Rising + Sunk + Apart + Fast; }

	private:
		void Note(const char* What, const Sim& S, double Value);
		bool bAir = false;
		int Loose = 0;
		int Wedged = 0;                 // pasos seguidos rozando un sólido al caer
		double Top = 0, LastVY = 0;
		std::vector<double> Last;
	};
}