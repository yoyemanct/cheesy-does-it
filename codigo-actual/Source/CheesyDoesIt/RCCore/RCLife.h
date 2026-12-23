// Vida del ratón: rebotes, sustos, caídas, festejos y gestos. Traducción de raton-vivo/vida.js del prototipo.
// Solo dibujo: lee la física y nunca la cambia. Todo avanza con Dt y sin azar.
#pragma once

namespace rc
{
	class MouseRig;
	struct PoseInput;

	enum class ECue
	{
		Jump,     // A = carga
		Land,     // A = golpe, B = inclinación
		Bump,     // chocó
		Fly,      // Kind = cuál de las cuatro caídas
		Thud,     // tocó el suelo tras caerse
		Back,     // volvió a la rueda
		Gesture,  // Kind = EGesture, A = segundos
	};
	enum class EGesture { None, Wave, Fist, Sad, Flat, Clap, Angry };

	struct Life
	{
		// Se afinan aquí
		static constexpr double Step = 8, StepV = 4.5;                 // cadencia de los pasos
		static constexpr double EarK[2] = {250, 205}, EarC = 7;        // rebote de cada oreja: rigidez y freno
		static constexpr double TailK = 120, TailC = 9;
		static constexpr double ScarfK = 130, ScarfC = 8;
		static constexpr double SquashK = 520, SquashC = 17;
		static constexpr double Danger0 = 0.3, Danger1 = 0.62;         // parte del límite de inclinación donde empieza y se llena el susto
		static constexpr double Beat = 2.8;                            // pulsos por segundo del vals
		static constexpr double Bar = 180.0 / 168.0;                   // segundos por compás

		double T = 0, Phase = 0, Hug = 0, Turn = 0, Squash = 0, SquashV = 0;
		double EarX[2] = {}, EarXV[2] = {}, EarO[2] = {}, EarOV[2] = {};
		double TailX = 0, TailXV = 0, TailY = 0, TailYV = 0, ChainX[9] = {}, ChainY[9] = {};
		double ScarfX[2] = {}, ScarfXV[2] = {}, ScarfZ[2] = {}, ScarfZV[2] = {}, ScarfLag[6] = {};
		double Danger = 0, Panic = 0, Accel = 0, LastV = 0;
		bool bNearMiss = false;
		double Scare = 0, ScarePause = 0, Relief = 0, Charge = 0, Calm = 0, Still = 0;
		int ReliefKind = 0;                                            // 1 se seca la frente, 2 puño arriba
		EGesture Gesture = EGesture::None;
		double GestureT = 0, GestureFor = 0, Shake = 0, Drop = 0, Finish = 0;
		int FallKind = 0;                                              // 0 maroma, 1 plancha, 2 corre en el aire, 3 trompo
		double FlyT = 0, Roll = 0, RestT = 0, Dance = 0;
		double Lift = 0;                                               // altura extra sobre la rueda, m

		void Cue(ECue What, double A = 0, double B = 0, int Kind = 0);
		void Pose(MouseRig& M, const PoseInput& O, double Dt);

	private:
		void PoseFall(MouseRig& M, const PoseInput& O, double Dt);
	};
}
