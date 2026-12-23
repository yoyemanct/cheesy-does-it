#pragma once
// Jugador simulado de la partida, nivel medio. Traducción de botduelo.js: va al arco libre más cercano,
// carga corriendo y suelta cerca del borde. No depende del motor.
#include <functional>
#include "RCCore/RCDuel.h"

namespace rc
{
	class DuelBot
	{
	public:
		DuelBot(int InPlayer, std::function<double()> InRandom) : Player(InPlayer), Random(std::move(InRandom)) {}
		Input Next(const Duel& D, double Dt);

	private:
		void Rethink();
		double Error() { return (Random() + Random() + Random() - 1.5) * 1.15; }

		int Player;
		std::function<double()> Random;
		int Target = -1;                 // arco al que va
		double Back = 0, Pending = 0;    // segundos retrocediendo y de reacción
		double ErrCharge = 0, ErrDistance = 0, ErrAngle = 0;
	};
}