#pragma once
// Corredor que mira hacia delante: sigue unos puntos de paso y, antes de cada hueco o pieza móvil, ensaya en copias
// del mundo y de su ratón cuándo salir y cuánto cargar. Piensa a trozos, sin gastar más de Budget pasos de física
// de ensayo por paso de juego, así que el cuadro no se alarga. No depende del motor.
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "RCCore/RCRace.h"

namespace rc
{
	class RacePlan
	{
	public:
		// Route: "ritmo m/s" y líneas "punto x z [pieza móvil que lo lleva]". Sin puntos no sirve y IsReady es falso
		void Load(const std::string& Route);
		void Tune(double InPace, double InLane, std::function<double()> InRandom);
		bool IsReady() const { return Path.size() > 1; }
		// Una vez por paso, antes de Race::Step y de vaciar los eventos de su Sim
		Input Next(const Race& R, int Player, double Dt);

		double Budget = 250;
		long Trials = 0, TrialSteps = 0; // lo que lleva pensado

	private:
		struct Point { double X = 0, Z = 0, At = 0; int Mover = -1; };
		struct Leap { double Delay = 0, Charge = 0; };
		struct Outcome { bool bSafe = false; double At = 0, V = 0, Life = 0; };
		// Copia de un momento, con solo lo que hay cerca
		struct Copy
		{
			explicit Copy(const Sim& S);
			World Map;
			Sim Me;
		};
		// Búsqueda del salto a partir de un momento. Age: segundos desde ese momento; negativa si aún no llega
		struct Study
		{
			Study(const Sim& S, double InAt, double InFloor) : Base(S), At(InAt), Floor(InFloor) {}
			Copy Base;
			double At, Floor, Age = 0, Room = 0;
			int Delay = 0, Charge = 0;
			std::vector<double> Good;       // por carga: segundos que aguanta donde cae; 0 = no sirve
			Leap Best;
			bool bOver = false;
		};
		enum class EDo { Hold, Go, Leap, Fly, Back };

		void Place(const World& W, const Point& P, double& X, double& Z) const;
		void Where(const World& W, double At, double& X, double& Z) const;
		double Project(const World& W, double X, double Z, double Near, double Behind, double Ahead) const;
		Input Drive(const Sim& S, double At) const;
		static Input Hold(const Sim& S);
		static Input Reverse(const Sim& S);
		// Rueda Go segundos hacia delante (o hacia atrás) y se detiene
		Outcome TryRoll(const Copy& From, double At, double Go, bool bBack, double Limit);
		Outcome TryLeap(const Copy& From, double At, const Leap& L);
		void Search(Study& Now);
		void Look(const Sim& S);

		std::vector<Point> Path;
		std::function<double()> Random;
		double Cruise = 4.7;             // m/s de esta ruta: que una persona que ya conoce el lugar le pueda ganar
		double Pace = 1, Lane = 0, Cap = 6, Rush = 0;
		double Here = 0, Best = 0;       // metros de ruta: donde va y lo más lejos que ha llegado
		double Credit = 0, Think = 0;
		double Stuck = 0, Patience = 2, Clock = 0;
		double Room = 2;                 // metros que deja antes de un borde para tomar carrera
		EDo Do = EDo::Hold;
		Leap Jump;
		bool bLost = true, bSure = false;
		std::shared_ptr<Study> Idea;
	};
}
