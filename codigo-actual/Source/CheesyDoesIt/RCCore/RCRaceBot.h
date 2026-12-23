#pragma once
// Corredor simulado: sigue la ruta de un guion y, al reaparecer, la retoma desde su control. No depende del motor.
#include <functional>
#include <string>
#include <vector>
#include "RCCore/RCRace.h"
#include "RCCore/RCRacePlan.h"
#include "RCCore/RCScript.h"

namespace rc
{
	class RaceBot
	{
	public:
		// Route: texto de un guion con órdenes de piloto. Cada corredor sortea su velocidad y su pulso
		RaceBot(const std::string& Route, int Player, std::function<double()> InRandom);
		bool IsReady() const { return Ahead.IsReady() || !Lines.empty(); }
		// Una vez por paso, antes de Race::Step y de vaciar los eventos de su Sim
		Input Next(const Race& R, int Player, double Dt);

		RacePlan Ahead;                  // rutas con puntos de paso: mira hacia delante

	private:
		struct Line { std::string Order; double Z = 0; bool bPlace = false; };
		void From(double Z);
		std::vector<Line> Lines;
		std::function<double()> Random;
		Script Run;
		std::vector<bool> Waits;         // por línea del guion en curso: aquí toca estarse quieto
		size_t Doing = 0;
		double Pace = 1, Lane = 0, Still = 0, Back = 0;
	};
}
