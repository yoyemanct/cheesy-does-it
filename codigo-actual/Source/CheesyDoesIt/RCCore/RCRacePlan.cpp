#include "RCCore/RCRacePlan.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <sstream>

namespace rc
{
	namespace
	{
		constexpr double PlanCharges[] = {0.03, 0.18, 0.33, 0.48, 0.63, 0.78, 0.9, 1.0};
		constexpr int PlanChargeCount = static_cast<int>(std::size(PlanCharges));
		constexpr int PlanDelayCount = 13;
		constexpr double PlanDelayStep = 0.12;
		constexpr double PlanSprint = 6.4;    // solo donde a paso normal no sale ningún salto
		constexpr double PlanAdvance = 0.4;   // quieto, busca el salto de dentro de este rato: lo que tarda en pensarlo
		constexpr double PlanLinger = 0.7;    // quieto sobre una pieza móvil, lo mínimo que debe aguantar ahí
		constexpr double PlanStay = 2;        // y lo máximo que se mira
		constexpr double PlanReach = 24;      // lo que se copia alrededor

		double PlanWrap(double A) { return std::atan2(std::sin(A), std::cos(A)); }
		void PlanBalance(const Sim& S, Input& In) { In.Bal = Clamp(-(S.Phi * 4 + S.DPhi * 1.5), -1, 1); }
	}

	RacePlan::Copy::Copy(const Sim& S) : Me(S)
	{
		const World& W = *S.W;
		Map.Movers = W.Movers;
		Map.Checks = W.Checks;
		Map.Finish = W.Finish;
		Map.Start = W.Start;
		Map.Floor = W.Floor;
		Map.Drop = W.Drop;
		Map.bTimetable = W.bTimetable;
		Map.PulleyCycle = W.PulleyCycle;
		Map.BalloonCycle = W.BalloonCycle;
		Map.TurnScale = W.TurnScale;
		Map.AirPush = W.AirPush;
		Me.On = -1;
		for (size_t I = 0; I < W.Cols.size(); ++I)
		{
			const Collider& C = W.Cols[I];
			const bool bBox = C.Shape == EShape::Box;
			const double DX = bBox ? S.X - Clamp(S.X, C.X0, C.X1) : std::max(0.0, std::fabs(S.X - C.CX) - C.R);
			const double DZ = bBox ? S.Z - Clamp(S.Z, C.Z0, C.Z1) : std::max(0.0, std::fabs(S.Z - C.CZ) - C.R);
			if (DX * DX + DZ * DZ > PlanReach * PlanReach) continue;
			if (S.On == static_cast<int>(I)) Me.On = static_cast<int>(Map.Cols.size());
			Map.Cols.push_back(C);
		}
		Me.Events.clear();
	}

	void RacePlan::Load(const std::string& Route)
	{
		Path.clear();
		Cruise = 4.7;
		std::istringstream In(Route);
		for (std::string Text; std::getline(In, Text);)
		{
			std::istringstream S(Text);
			std::string Word;
			Point P;
			if (!(S >> Word)) continue;
			if (Word == "ritmo") S >> Cruise;
			if (!(S >> P.X >> P.Z) || Word != "punto") continue;
			if (!(S >> P.Mover)) P.Mover = -1;
			P.At = Path.empty() ? 0 : Path.back().At + std::max(0.01, Hypot(P.X - Path.back().X, P.Z - Path.back().Z));
			Path.push_back(P);
		}
	}

	void RacePlan::Tune(double InPace, double InLane, std::function<double()> InRandom)
	{
		Pace = InPace;
		Lane = InLane;
		Random = std::move(InRandom);
		Cap = Cruise * Pace;
	}

	// Los puntos que van sobre una pieza se mueven con ella
	void RacePlan::Place(const World& W, const Point& P, double& X, double& Z) const
	{
		const bool bRides = P.Mover >= 0 && P.Mover < static_cast<int>(W.Movers.size());
		X = P.X + (bRides ? W.Movers[static_cast<size_t>(P.Mover)].OX : 0);
		Z = P.Z + (bRides ? W.Movers[static_cast<size_t>(P.Mover)].OZ : 0);
	}

	void RacePlan::Where(const World& W, double At, double& X, double& Z) const
	{
		const auto Next = std::lower_bound(Path.begin() + 1, Path.end() - 1, At, [](const Point& P, double V) { return P.At < V; });
		const Point &A = *(Next - 1), &B = *Next;
		const double T = Clamp((At - A.At) / (B.At - A.At), 0, 1);
		double AX, AZ, BX, BZ;
		Place(W, A, AX, AZ);
		Place(W, B, BX, BZ);
		X = Lerp(AX, BX, T);
		Z = Lerp(AZ, BZ, T);
	}

	// Metros de ruta del punto más cercano, buscando solo entre Behind antes y Ahead después de Near
	double RacePlan::Project(const World& W, double X, double Z, double Near, double Behind, double Ahead) const
	{
		double Closest = 1e18, Found = Near;
		const auto From = std::lower_bound(Path.begin() + 1, Path.end(), Near - Behind, [](const Point& P, double V) { return P.At < V; });
		for (size_t I = static_cast<size_t>(From - Path.begin()); I < Path.size() && Path[I - 1].At <= Near + Ahead; ++I)
		{
			double AX, AZ, BX, BZ;
			Place(W, Path[I - 1], AX, AZ);
			Place(W, Path[I], BX, BZ);
			const double DX = BX - AX, DZ = BZ - AZ, Long = DX * DX + DZ * DZ;
			const double T = Long < 1e-9 ? 0 : Clamp(((X - AX) * DX + (Z - AZ) * DZ) / Long, 0, 1);
			const double PX = X - AX - DX * T, PZ = Z - AZ - DZ * T, D = PX * PX + PZ * PZ;
			if (D < Closest - 1e-9)
			{
				Closest = D;
				Found = Lerp(Path[I - 1].At, Path[I].At, T);
			}
		}
		return Found;
	}

	Input RacePlan::Drive(const Sim& S, double At) const
	{
		double X, Z, X2, Z2;
		const double Eye = At + Clamp(std::fabs(S.V) * 0.45, 1.2, 3);
		Where(*S.W, Eye, X, Z);
		Where(*S.W, Eye + 0.5, X2, Z2);
		const double DX = X2 - X, DZ = Z2 - Z, Long = std::max(0.01, Hypot(DX, DZ));
		X -= DZ / Long * Lane; // cada uno por su lado
		Z += DX / Long * Lane;
		const double Off = PlanWrap(std::atan2(X - S.X, S.Z - Z) - S.Yaw), Turned = std::fabs(Off);
		Input In;
		In.Steer = Clamp(3.2 * Off - 0.7 * S.YawR, -1, 1);
		const double Want = S.bCharging && Turned < 1.2 ? Cap : Turned > 0.9 ? 0.6 : Turned > 0.4 ? std::min(Cap, 2.5) : Cap;
		In.bGo = S.V < Want;
		In.bBrake = S.V > Want + 0.4 && S.V > 0.2;
		PlanBalance(S, In);
		return In;
	}

	Input RacePlan::Hold(const Sim& S)
	{
		Input In;
		In.bBrake = S.V > 0.12;
		In.bGo = S.V < -0.12;
		PlanBalance(S, In);
		return In;
	}

	Input RacePlan::Reverse(const Sim& S)
	{
		Input In;
		In.bBrake = true;
		PlanBalance(S, In);
		return In;
	}

	static bool PlanFailed(const Sim& S)
	{
		return S.State != EState::Play || (S.bGround && S.On >= 0 && S.W->Cols[static_cast<size_t>(S.On)].bLost);
	}

	RacePlan::Outcome RacePlan::TryRoll(const Copy& From, double At, double Go, bool bBack, double Limit)
	{
		World Map = From.Map;
		Sim S = From.Me;
		S.W = &Map;
		++Trials;
		double Rest = 0;
		int Count = 0;
		Outcome Out{true, At, 0};
		for (double Time = 0; Time < Limit; Time += FixedDt, ++Count)
		{
			if (Count % 3 == 0) At = Project(Map, S.X, S.Z, At, 2, 6);
			if (S.bGround) Out.At = At; // si se cae, hasta aquí había suelo
			S.Step(FixedDt, Time >= Go ? Hold(S) : bBack ? Reverse(S) : Drive(S, At));
			S.Events.clear();
			if (S.bDone) { Out = {true, 1e6, Cap}; break; }
			if (PlanFailed(S)) { Out.bSafe = false; break; }
			Rest = Time >= Go && S.bGround && std::fabs(S.V) < 0.2 ? Rest + FixedDt : 0;
			if (Rest > (Go < Limit && S.On >= 0 && Map.Cols[static_cast<size_t>(S.On)].Mover >= 0 ? PlanLinger : 0.25)) break;
		}
		Credit -= Count;
		TrialSteps += Count;
		if (!Out.bSafe || S.bDone) return Out;
		return {S.bGround, S.bGround ? Project(Map, S.X, S.Z, At, 2, 6) : Out.At, S.V};
	}

	// Rueda, carga, salta y se detiene al caer
	RacePlan::Outcome RacePlan::TryLeap(const Copy& From, double At, const Leap& L)
	{
		World Map = From.Map;
		Sim S = From.Me;
		S.W = &Map;
		++Trials;
		double Landed = -1, Rest = 0, Rested = 0;
		bool bLoosed = false, bFlew = false;
		int Count = 0;
		Outcome Out;
		for (double Time = 0; Time < L.Delay + 3.4 + PlanStay; Time += FixedDt, ++Count)
		{
			if (Count % 3 == 0) At = Project(Map, S.X, S.Z, At, 2, 6);
			Input In = Landed < 0 || Time - Landed < 0.1 ? Drive(S, At) : Hold(S);
			if (!bLoosed)
			{
				In.bJump = Time >= L.Delay && !(S.bCharging && S.Charge >= L.Charge);
				bLoosed = S.bCharging && !In.bJump;
			}
			else if (Landed < 0)
			{
				bFlew = bFlew || !S.bGround;
				if (bFlew && S.bGround) Landed = Time;
			}
			S.Step(FixedDt, In);
			S.Events.clear();
			if (PlanFailed(S)) break;
			if (S.bDone) { Out = {true, 1e6, 0, PlanStay}; break; }
			Rest = Landed >= 0 && S.bGround && std::fabs(S.V) < 0.2 ? Rest + FixedDt : 0;
			Rested = std::max(Rested, Rest);
			// sobre una pieza móvil hay que comprobar que siga ahí un rato: el justo para pensar el salto siguiente
			const bool bRides = S.On >= 0 && Map.Cols[static_cast<size_t>(S.On)].Mover >= 0;
			if (Rest > 0.25 && Out.At <= 0) Out.At = Project(Map, S.X, S.Z, At, 2, 6);
			if (Rest > (bRides ? PlanStay : 0.25)) break;
		}
		Credit -= Count;
		TrialSteps += Count;
		if (S.bDone) return Out;
		Out.Life = Landed < 0 ? 0 : !PlanFailed(S) && S.bGround && (S.On < 0 || Map.Cols[static_cast<size_t>(S.On)].Mover < 0) ? PlanStay : Rested;
		Out.bSafe = Out.Life > PlanLinger;
		return Out;
	}

	// Ensaya mientras quede crédito. Se queda con el salto que más margen tiene: el que también sale cargando algo más o algo menos
	void RacePlan::Search(Study& Now)
	{
		while (Credit > 0 && !Now.bOver)
		{
			const double Delay = Now.Delay * PlanDelayStep;
			if (Now.Charge == 0)
			{
				if (Delay < Now.Age + 0.02) { Now.bOver = ++Now.Delay >= PlanDelayCount; continue; } // ya pasó
				if (Now.Delay > 0 && !TryRoll(Now.Base, Now.At, Delay, false, Delay).bSafe) { Now.bOver = true; return; } // ya no queda suelo
				Now.Good.assign(PlanChargeCount, 0);
			}
			const Outcome O = TryLeap(Now.Base, Now.At, {Delay, PlanCharges[Now.Charge]});
			Now.Good[static_cast<size_t>(Now.Charge)] = O.bSafe && O.At > Now.Floor + 0.6 ? O.Life : 0;
			if (++Now.Charge < PlanChargeCount) continue;
			for (int C = 0; C < PlanChargeCount; ++C)
			{
				if (Now.Good[static_cast<size_t>(C)] <= 0) continue;
				int A = C, B = C;
				while (A > 0 && Now.Good[static_cast<size_t>(A - 1)] > 0) --A;
				while (B + 1 < PlanChargeCount && Now.Good[static_cast<size_t>(B + 1)] > 0) ++B;
				const double Score = 4 + std::min(C - A, B - C) + 0.2 * (B - A) - 0.04 * Now.Delay - 0.02 * C + 1.5 * (Now.Good[static_cast<size_t>(C)] - PlanStay);
				if (Score > Now.Room) { Now.Room = Score; Now.Best = {Delay, PlanCharges[C]}; }
			}
			Now.Charge = 0;
			Now.bOver = ++Now.Delay >= PlanDelayCount || Now.Room > 5.3;
		}
	}

	// Cada poco: ¿se puede seguir rodando? Si no, ¿se puede acercar más y parar a tiempo? Y si tampoco, buscar un salto
	void RacePlan::Look(const Sim& S)
	{
		Think = 0.15;
		const Copy Now(S);
		const Outcome Far = TryRoll(Now, Here, 1.7, false, 1.7);
		if (Far.bSafe && Far.At > Here + 1 && Far.V > 1)
		{
			Do = EDo::Go;
			Idea.reset();
			return;
		}
		const Outcome Near = TryRoll(Now, Here, 0.2, false, 1.6 + PlanLinger);
		const EDo Was = Do;
		// se detiene antes del borde, con sitio para tomar carrera
		const bool bHopes = Do == EDo::Go && (!Idea || !Idea->bOver || Idea->Room > 0);
		Do = Near.bSafe && Near.At > Here + 0.05 && Near.At < Far.At - (bHopes ? 0.3 : Room) ? EDo::Go : EDo::Hold;
		if (Do != Was) Idea.reset();
		if (!Idea)
		{
			Idea = std::make_shared<Study>(S, Here, std::max(Here, Far.At));
			if (Do == EDo::Hold)
			{
				// parado hay que pensar con adelanto: las piezas se mueven mientras tanto
				Study& New = *Idea;
				for (double Time = 0; Time < PlanAdvance; Time += FixedDt) { New.Base.Me.W = &New.Base.Map; New.Base.Me.Step(FixedDt, Hold(New.Base.Me)); }
				New.Base.Me.Events.clear();
				New.Age = -PlanAdvance;
				Credit -= PlanAdvance / FixedDt;
			}
		}
		if (Do != EDo::Hold || Stuck < Patience || (Idea && Idea->Room > 0)) return;
		// ningún salto sale desde aquí: prueba con más o con menos carrera
		Stuck = 0;
		Cap = PlanSprint;
		Rush = Here + 9;
		// si lo que viene no se mueve, esperar no sirve de nada
		Patience = std::any_of(Path.begin(), Path.end(), [this](const Point& P) { return P.Mover >= 0 && P.At > Here && P.At < Here + 9; }) ? 1 + Random() * 1.5 : 0.9;
		Room = 0.6 + Random() * 3.4;
		if (Far.At - Here > Room) return;
		for (const double Time : {1.3, 0.9, 0.5})
		{
			if (!TryRoll(Now, Here, Time, true, Time + 1 + PlanLinger).bSafe) continue;
			Do = EDo::Back;
			Clock = Time;
			Idea.reset();
			return;
		}
	}

	Input RacePlan::Next(const Race& R, int Player, double Dt)
	{
		const Sim& S = *R.Sims[static_cast<size_t>(Player)];
		for (const Event& E : S.Events) bLost = bLost || E.Type == EEvent::Respawn || E.Type == EEvent::GetUp;
		if (R.T < 0 || S.bDone || Path.size() < 2 || S.State != EState::Play) return {};
		if (bLost)
		{
			Here = Best = Project(*S.W, S.X, S.Z, 0, 0, 1e9);
			Do = EDo::Hold;
			Idea.reset();
			Think = Stuck = 0;
			Room = 1.5 + Random();
			bLost = false;
		}
		Credit = std::min(Credit + Budget, Budget);
		Here = Project(*S.W, S.X, S.Z, Here, 2, 6);
		Stuck = Here > Best + 0.4 ? 0 : Stuck + Dt;
		Best = std::max(Best, Stuck > 0 ? Best : Here);

		if (Cap > Cruise * Pace && Here > Rush && Do == EDo::Go)
		{
			Cap = Cruise * Pace;
			Idea.reset();
			Think = 0;
		}

		if (Do == EDo::Fly)
		{
			if (!S.bGround || S.bJumped) return Drive(S, Here);
			Do = EDo::Go;
			Think = 0;
		}
		if (Do == EDo::Leap)
		{
			Input In = Drive(S, Here);
			if (!bSure && Clock + Dt >= Jump.Delay)
			{
				// justo antes de cargar lo ensaya desde donde de verdad está: pueden haberlo empujado
				const Copy Now(S);
				const double Shaky = Clamp(Jump.Charge + (Random() + Random() - 1) * 0.06, 0.02, 1); // el pulso
				bSure = true;
				if (TryLeap(Now, Here, {0, Shaky}).bSafe) Jump.Charge = Shaky;
				else bSure = TryLeap(Now, Here, {0, Jump.Charge}).bSafe;
			}
			if (!bSure && Clock + Dt >= Jump.Delay)
			{
				Do = EDo::Go;
				Think = 0;
			}
			else
			{
				Clock += Dt;
				if (Clock < Jump.Delay) return In;
				In.bJump = !(S.bCharging && S.Charge >= Jump.Charge);
				if (!In.bJump || (!S.bGround && !S.bCharging)) Do = EDo::Fly;
				return In;
			}
		}
		if (!S.bGround) return Drive(S, Here);
		if (Do == EDo::Back)
		{
			if ((Clock -= Dt) > 0) return Reverse(S);
			Do = EDo::Hold;
			Think = Stuck = 0;
		}
		if ((Think -= Dt) <= 0) Look(S);
		if (Idea)
		{
			Study& Now = *Idea;
			Search(Now);
			const bool bNow = Now.Room > 0 && (Do == EDo::Hold ? Now.Age >= -0.5 * FixedDt : Now.bOver || Now.Age + 0.03 >= Now.Best.Delay);
			if (bNow)
			{
				Jump = Now.Best;
				bSure = false;
				Clock = std::max(0.0, Now.Age);
				Do = EDo::Leap;
				Idea.reset();
				return Next(R, Player, 0);
			}
			Now.Age += Dt;
			if (Now.Age > (Do == EDo::Hold ? FixedDt : 0.6) && (Now.bOver || Do == EDo::Hold)) Idea.reset();
		}
		return Do == EDo::Go ? Drive(S, Here) : Do == EDo::Back ? Reverse(S) : Hold(S);
	}
}
