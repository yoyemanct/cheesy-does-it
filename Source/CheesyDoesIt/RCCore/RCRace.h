#pragma once
// Carrera de 2 a 4 en el mismo mapa y a la vez: se ven, chocan y gana el primero en llegar. No depende del motor.
#include <functional>
#include <memory>
#include <vector>
#include "RCCore/RCSim.h"

namespace rc
{
	struct RaceRules
	{
		double Ready = 3;        // cuenta atrás antes de salir
		double LastCall = 30;    // segundos que quedan para los demás cuando llega el primero
		double Bump = 0.62;      // radio de contacto entre ruedas
		double Ghost = 2.5;      // segundos sin choques al salir y al reaparecer
		double Behind = 20;      // el último, si va más atrás que esto, reaparece un control más adelante
		double Margin = 5;       // pero nunca a menos de esto del primero
	};

	enum class ERaceEvent { Go, Lead, Finish, LastCall, Over, Lift, Stomp, Hit };
	struct RaceEvent { ERaceEvent Type; int A = -1, B = -1; double Value = 0; };

	class Race
	{
	public:
		// Easy: modo relajado de cada jugador. Random entre 0 y 1, sin llegar a 1
		Race(World& InWorld, const std::vector<EWheel>& Wheels, const std::vector<bool>& Easy, std::function<double()> InRandom, RaceRules InRules = {});
		~Race();
		Race(const Race&) = delete;
		Race& operator=(const Race&) = delete;

		void Step(double Dt, const std::vector<Input>& In);
		void Retry(int Player);                                // vuelve a su último control; cuenta como caída
		int Count() const { return static_cast<int>(Sims.size()); }
		double Progress(int Player) const;                     // metros de recorrido, siguiendo los controles
		std::vector<int> Order() const;                        // jugadores del primero al último
		bool Ghosted(int Player) const { return Ghost[static_cast<size_t>(Player)] > 0 || Finish[static_cast<size_t>(Player)] >= 0; }

		RaceRules Rules;
		std::vector<std::unique_ptr<Sim>> Sims;
		std::vector<double> Finish;      // tiempo de llegada; negativo = aún corre o no llegó
		std::vector<RaceEvent> Events;   // los vacía quien los consume
		double T = 0;                    // tiempo de carrera; negativo durante la cuenta atrás
		double Left = -1;                // segundos que quedan tras la primera llegada; negativo = nadie ha llegado
		int Leader = -1;
		bool bDone = false;

	private:
		std::vector<Respawn> Grid();
		void Lift(size_t Player);
		void Roofs(size_t Player, double Dt);
		World* W;
		std::function<double()> Random;
		std::vector<double> Ghost;
		std::vector<double> Lost;        // cuenta atrás tras caer donde ya no hay vuelta; 0 = no
		std::vector<Respawn> Path;       // salida, controles y meta
		std::vector<double> Along;       // metros recorridos al llegar a cada punto
	};
}
