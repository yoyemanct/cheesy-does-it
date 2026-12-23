#pragma once
// Choques y pisotones entre ratones. Los usan la partida de la plaza y la carrera. No depende del motor.
#include <functional>
#include <vector>
#include "RCCore/RCSim.h"

namespace rc
{
	struct Bumper
	{
		// Tell(pisotón, quién, a quién, fuerza): en un choque el orden no dice quién golpeó
		static void Contact(const std::vector<Sim*>& Sims, double Radius, const std::function<double()>& Random, const std::function<void(bool, size_t, size_t, double)>& Tell);
	};
}
