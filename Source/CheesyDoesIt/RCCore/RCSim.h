// Física de Cheesy Does It. Traducción literal de la clase Sim del prototipo (p4.js).
// C++ puro, sin nada de Unreal: se compila y se prueba fuera del motor (ver Tests/).
// Metros, ejes originales: X a la derecha, Y arriba, el avance es -Z.
#pragma once

#include <string>
#include <vector>

namespace rc
{
	constexpr double Radius = 0.55;      // radio de la rueda
	constexpr double Gravity = 17.0;
	constexpr double StepHeight = 0.3;   // canto más alto que sube rodando
	constexpr double FixedDt = 1.0 / 120.0;
	constexpr double NoSupport = -1e9;

	double Clamp(double X, double A, double B);
	double Lerp(double A, double B, double T);
	double Damp(double A, double B, double K, double Dt);
	double Sign(double X);               // Math.sign: 0 si X es 0
	double Hypot(double A, double B);    // mismo algoritmo que Math.hypot de V8

	struct WheelStats
	{
		double V, A, Stab, Jump;
	};
	enum class EWheel { Queso, Chapa, Ficha, Dona };
	const WheelStats& GetWheel(EWheel Wheel);

	enum class EShape { Box, Cylinder, Sphere };

	struct Collider
	{
		EShape Shape = EShape::Box;
		double X0 = 0, X1 = 0, Z0 = 0, Z1 = 0;   // caja
		double Y0 = 0, Y1 = 0, Bot = 0;          // altura en Z1 y en Z0 (rampa), y fondo
		double CX = 0, CY = 0, CZ = 0, R = 0;    // cilindro y esfera
		bool bLost = false;
		int Mover = -1;
		double VX = 0, VY = 0, VZ = 0;
	};

	// Pulley y PulleyMate son las dos cestas de una polea: van seguidas en la lista (A y luego B).
	// Los que van antes de Pulley solo dependen del reloj; de Pulley en adelante los mueve StepReactive.
	enum class EMover { Slide, Pendulum, Sink, Bellows, Glide, Sway, Pulley, PulleyMate, Balloon };

	struct Mover
	{
		EMover Kind = EMover::Slide;
		int Axis = 0;                            // 0 x, 1 y, 2 z
		double Amp = 0, W = 0;
		double X = 0, Y = 0, Z = 0, L = 1, Ph = 0; // pivote, solo péndulo
		// disco que se hunde a compás (Sink): Amp metros durante Down de cada Cycle compases de Beat segundos, con rampas de Ramp; Ph en compases
		double Beat = 1, Cycle = 4, Down = 1, Ramp = 0.16;
		// placa de fuelle (Bellows): se aleja Amp metros hacia delante; abre en Open compases, espera Hold, cierra en Open y espera Shut
		double Open = 1, Hold = 1, Shut = 1;
		// pieza de ida y vuelta (Glide): en cada Cycle espera Start, avanza (X, Y, Z) en Open, se queda Hold y vuelve en Shut.
		// Con bBack su sitio de los datos es el del final: empieza desplazada y llega a él, como un toldo que se abre
		double Start = 0;
		bool bBack = false;
		// pieza que se mece (Sway): (X, Y, Z) metros a cada lado de su sitio, un vaivén por Cycle. La altura va Lag radianes adelantada
		double Lag = 0;
		// estado
		double OX = 0, OY = 0, OZ = 0;           // desplazamiento actual
		double Angle = 0;                        // péndulo: giro en Z
		// polea y globo: reaccionan a quien se sube. Pos es la altura ganada por A, o lo avanzado por el globo
		double Range = 0, VMax = 0, Acc = 0;     // recorrido, velocidad máxima, aceleración
		double Wait = 0;                         // segundos vacío antes de volver a su sitio
		bool bSack = true;                       // la polea usa un saco como segundo jugador
		double Pos = 0, Vel = 0, Empty = 0;
		bool bSackDown = false;
		int Dir = 0;
	};

	// cuánto está hundido un disco Sink: 0 arriba, 1 abajo. También sirve al dibujo
	double Sunk(const Mover& M, double Time);
	// cuánto está abierta una placa de fuelle: 0 cerrada, 1 abierta
	double Opened(const Mover& M, double Time);
	// cuánto ha avanzado una pieza de ida y vuelta: 0 en espera, 1 al final
	double Glided(const Mover& M, double Time);
	// avisa desde Lead compases antes de volver hasta que termina
	// borde de un pan (rojo justo antes de moverse) o de una tecla (azul desde antes de hundirse hasta que empieza a volver)
	bool EdgeWarns(const Mover& M, double Time, bool bKey);
	bool Leaving(const Mover& M, double Time, double Lead = 0.6);
	// compases desde el comienzo del ciclo
	double CycleBeat(const Mover& M, double Time);
	// el disco avisa (luz azul) desde Lead compases antes de hundirse hasta que vuelve
	bool Warned(const Mover& M, double Time, double Lead = 0.6);

	struct Bit { double X = 0, Y = 0, Z = 0; bool bGot = false; };
	struct Respawn { double X = 0, Y = 0, Z = 0, Yaw = 0, R = 3.2; };
	struct Goal { bool bValid = false; double X = 0, Y = 0, Z = 0, R = 0; };

	class Sim;

	struct World
	{
		std::vector<Sim*> Sims;                  // quienes comparten el mundo; vacío = un solo jugador
		std::vector<Collider> Cols;
		std::vector<Mover> Movers;
		std::vector<Bit> Bits;
		std::vector<Respawn> Checks;
		Goal Finish;
		Respawn Start;
		double Floor = -7;
		double Drop = 0;                         // si no es 0, se pierde al caer Drop metros bajo el último control
		// En una carrera las cestas y el globo van solos, a horario e igual para todos: si reaccionaran a quien se sube, uno dejaría sin paso a los demás
		bool bTimetable = false;
		double PulleyCycle = 6, BalloonCycle = 11;  // segundos de ida y vuelta
		double TurnScale = 1;                    // la partida con cámara fija gira más rápido
		double AirPush = 1.1;                    // empuje hacia delante en el aire, m/s²
	};

	struct Input
	{
		bool bGo = false, bBrake = false, bJump = false;
		double Steer = 0, Bal = 0;
	};

	enum class EEvent { Charge, Jump, Land, Bump, Fall, Thud, Lost, Void, Respawn, GetUp, Bit, Check, Goal, Launch };
	struct Event
	{
		EEvent Type;
		double Value = 0;  // fuerza, carga del salto, o índice de quesito / control
	};

	enum class EState { Play, Fall, Void };

	class Sim
	{
	public:
		Sim(World& InWorld, EWheel InWheel, bool bInEasy);

		void Spawn(const Respawn& At);
		void MoveWorld(double Dt);
		void Fall();
		void Step(double Dt, Input In);
		// Altura del apoyo bajo la rueda, o NoSupport. Límite = altura máxima aceptada.
		double Support(double PX, double PZ, double Limit);
		bool Pinched() const;
		double LeanLimit() const { return bEasy ? 1.02 : 0.88; }

		World* W;
		WheelStats K;
		bool bEasy;
		double T = 0, Time = 0;
		bool bStarted = false, bDone = false;
		int Falls = 0;
		std::vector<Event> Events;
		Respawn CP;
		int CheckIndex = -1;

		double X = 0, Y = 0, Z = 0, Yaw = 0;
		double VX = 0, VY = 0, VZ = 0, V = 0;
		double Phi = 0, DPhi = 0, YawR = 0;
		bool bGround = true;
		int On = -1;               // índice del apoyo, -1 = ninguno
		double Charge = 0;
		bool bCharging = false;
		EState State = EState::Play;
		double StT = 0, Spin = 0, Coyote = 0, Air = 0, Grace = 0;
		bool bJumped = false;
		double Side = 1;

	private:
		void Emit(EEvent Type, double Value = 0) { Events.push_back(Event{Type, Value}); }
		void Assist(double Dt);
		void ResetReactive();
		void StepReactive(double Dt);
		void StepTimetable(double Dt);
		void LandReactive(double Impact);
		int Riders(int MoverIndex) const;
		void Rise(double Dt);
		void Duck();
		void Walls();
		friend struct Bumper;
		void Push(double NX, double NZ, double P) { X += NX * P; Z += NZ * P; }
		void Triggers();

		int SupportIndex = -1;
		bool bJumpHeld = false;
		bool bPressed = true;      // había algún botón apretado en el paso anterior
		bool bNeedRelease = true;  // el salto no carga hasta soltar el botón que reapareció
		double VYSmooth = 0;
		double StepDt = 0;
		double HitUntil = -1e9;
	};
}
