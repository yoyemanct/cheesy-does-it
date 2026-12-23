#pragma once
// Partida de 2 a 4 en la misma pantalla. Mismas reglas que duelo.js del prototipo. No depende del motor.
#include <functional>
#include <memory>
#include <vector>
#include "RCCore/RCSim.h"

namespace rc
{
	struct Arch { double X = 0, Y = 0, Z = 0, R = 0; };   // centro, altura y radio de su tarima

	struct DuelRules
	{
		double Turn = 2, Air = 3.4;      // giro y empuje en el aire con cámara fija
		int Target = 5;                  // puntos para ganar
		double Reach = 1.15;             // radio en que se cruza el arco
		double Pause = 1.1;              // segundos entre rondas
		double Bump = 0.62;              // radio de contacto entre ruedas
		double Nearer = 1.5;             // metros de ventaja por punto para quien va último
		int NearerCap = 2;
		int Rematch = 2;                 // rondas seguidas sin puntuar para que el próximo punto valga doble; 0 = nunca
		double Patience = 15;            // segundos que quedan para los demás arcos tras el primer punto de la ronda
	};

	enum class EDuelEvent { Open, Point, Close, Tie, Win, Stomp, Hit };
	struct DuelEvent { EDuelEvent Type; int A = -1, B = -1; double Value = 0; };

	// Palanca relativa a la pantalla (derecha +X, hacia la cámara +Z) convertida en las órdenes de la rueda.
	Input Steering(const Sim& S, double AX, double AZ, bool bJump);

	class Duel
	{
	public:
		Duel(World& InWorld, std::vector<Arch> InArches, const std::vector<Respawn>& Starts, const std::vector<EWheel>& Wheels, std::function<double()> InRandom, DuelRules InRules = {});
		~Duel();
		Duel(const Duel&) = delete;
		Duel& operator=(const Duel&) = delete;

		void Step(double Dt, const std::vector<Input>& In);
		bool Free(int Player) const { return bFree[static_cast<size_t>(Player)]; }  // aún puede puntuar en esta ronda
		int Count() const { return static_cast<int>(Sims.size()); }

		DuelRules Rules;
		std::vector<Arch> Arches;
		std::vector<std::unique_ptr<Sim>> Sims;
		std::vector<int> Points, Missed;
		std::vector<int> Lit;            // arcos encendidos que quedan
		std::vector<DuelEvent> Events;   // los vacía quien los consume
		int Round = 0, Winner = -1;
		bool bDone = false;
		double T = 0, Wait = 1.6;

	private:
		void Open();
		void Contact();
		double Distance(const Sim& S, const Arch& A) const;
		World* W;
		std::function<double()> Random;
		std::vector<bool> bFree;
		std::vector<int> Last;
		bool bTieBreak = false;
		double SinceFirst = -1;
	};
}
