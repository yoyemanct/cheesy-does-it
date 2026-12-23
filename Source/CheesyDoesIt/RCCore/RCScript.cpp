#include "RCCore/RCScript.h"

// Va también en la versión final: el rival de la carrera de París lee su ruta con esto
#include <cmath>
#include <cstdio>
#include <sstream>

namespace rc
{
	bool Script::Load(const std::string& Text, std::string& Error)
	{
		std::istringstream In(Text);
		std::string Line;
		for (int Number = 1; std::getline(In, Line); ++Number)
		{
			Line = Line.substr(0, Line.find('#'));
			std::istringstream S(Line);
			std::string K;
			if (!(S >> K)) continue;
			Order O;
			O.Line = Number;
			bool bOk = true;
			if (K == "nivel") S >> Level;
			else if (K == "rueda")
			{
				std::string N;
				S >> N;
				bOk = N == "queso" || N == "chapa" || N == "ficha" || N == "dona";
				Wheel = N == "chapa" ? EWheel::Chapa : N == "ficha" ? EWheel::Ficha : N == "dona" ? EWheel::Dona : EWheel::Queso;
			}
			else if (K == "facil") S >> bEasy;
			else if (K == "semilla") S >> Seed;
			else if (K == "fase") S >> Phase;
			else if (K == "fin") S >> End;
			else if (K == "salida") { S >> SpawnAt.X >> SpawnAt.Y >> SpawnAt.Z >> SpawnAt.Yaw; bSpawn = true; }
			else if (K == "foto") { Photo P; S >> P.At >> P.Name; Photos.push_back(P); }
			else if (K == "t")
			{
				Timed T;
				std::string N;
				S >> T.T0 >> T.T1 >> N;
				if (N == "rodar") T.Key = EKey::Go;
				else if (N == "frenar") T.Key = EKey::Brake;
				else if (N == "saltar") T.Key = EKey::Jump;
				else if (N == "girar") { T.Key = EKey::Steer; S >> T.Value; }
				else if (N == "equilibrio") { T.Key = EKey::Bal; S >> T.Value; }
				else bOk = false;
				Keys.push_back(T);
			}
			else if (K == "ir") { O.Kind = EOrder::Go; S >> O.A >> O.B >> O.C; Orders.push_back(O); }
			else if (K == "salto") { O.Kind = EOrder::Jump; S >> O.A >> O.B >> O.C >> O.D; Orders.push_back(O); }
			else if (K == "brinco") { O.Kind = EOrder::Hop; S >> O.A; Orders.push_back(O); }
			else if (K == "parar") { O.Kind = EOrder::Stop; Orders.push_back(O); }
			else if (K == "mirar") { O.Kind = EOrder::Look; S >> O.A; Orders.push_back(O); }
			else if (K == "esperar") { O.Kind = EOrder::Wait; S >> O.A >> O.B >> O.C >> O.D; Orders.push_back(O); }
			else bOk = false;
			if (!bOk || !S)
			{
				Error = "linea " + std::to_string(Number) + ": " + Line;
				return false;
			}
		}
		return true;
	}

	static double Wrap(double A) { return std::atan2(std::sin(A), std::cos(A)); }

	Input Script::Next(const Sim& S, double Dt)
	{
		Input In;
		const bool bPlay = S.State == EState::Play && !S.bDone;
		if (!PilotDone() && bPlay)
		{
			const Order O = Orders[Current];
			bool bNext = false;
			const auto Turn = [&](double Want) { In.Steer = Clamp(3.2 * Wrap(Want - S.Yaw) - 0.7 * S.YawR, -1, 1); return std::fabs(Wrap(Want - S.Yaw)); };
			const auto Speed = [&](double Want) { In.bGo = S.V < Want; In.bBrake = S.V > Want + 0.4 && S.V > 0.2; };
			if (O.Kind == EOrder::Go || O.Kind == EOrder::Jump)
			{
				const double DX = O.A - S.X, DZ = O.B - S.Z, Dist = Hypot(DX, DZ);
				const double Ahead = DX * std::sin(S.Yaw) - DZ * std::cos(S.Yaw);
				if (Stage == 0)
				{
					const double Off = Turn(std::atan2(DX, -DZ));
					// cargando no frena para apuntar: perdería el salto en plataformas cortas
					Speed(S.bCharging && Off < 1.2 ? O.C : Off > 0.6 ? 0.0 : Off > 0.25 ? std::min(O.C, 2.0) : O.C);
					if (O.Kind == EOrder::Go) bNext = Dist < 0.5 || (Dist < 1.2 && Ahead < 0);
					else
					{
						// empieza a cargar a la distancia que recorre mientras carga, y suelta en el punto
						In.bJump = S.bCharging || Dist < std::max(0.3, S.V) * 0.85 * O.D + 0.05;
						if (S.bCharging && (Dist < 0.12 || Ahead < 0)) { In.bJump = false; Stage = 1; }
					}
				}
				else if (Stage == 1) Stage = S.bGround ? 1 : 2; // soltado: espera a despegar
				else bNext = S.bGround;
			}
			else if (O.Kind == EOrder::Hop)
			{
				In.bBrake = S.V > 0.1;
				In.bGo = S.V < -0.1;
				if (Stage == 0)
				{
					In.bJump = S.bGround && S.Charge < O.A;
					if (S.bCharging && !In.bJump) Stage = 1;
				}
				else if (Stage == 1) Stage = S.bGround ? 1 : 2;
				else bNext = S.bGround;
			}
			else if (O.Kind == EOrder::Stop)
			{
				In.bBrake = S.V > 0.15;
				In.bGo = S.V < -0.15;
				bNext = std::fabs(S.V) <= 0.15;
			}
			else if (O.Kind == EOrder::Look)
			{
				bNext = Turn(O.A) < 0.03 && std::fabs(S.YawR) < 0.1;
				In.bBrake = S.V > 0.15;
				In.bGo = S.V < -0.15;
			}
			else
			{
				const Mover& M = S.W->Movers.at(static_cast<size_t>(O.A));
				const double At = M.Kind == EMover::Pendulum ? M.Angle : M.Kind == EMover::Balloon ? M.OZ : M.Kind >= EMover::Pulley ? M.OY : M.Axis == 0 ? M.OX : M.Axis == 1 ? M.OY : M.OZ;
				In.bBrake = S.V > 0.15;
				In.bGo = S.V < -0.15;
				bNext = bHasLast && At >= O.B && At <= O.C && (O.D == 0 || (At - Last) * O.D > 0);
				Last = At;
				bHasLast = true;
			}
			if (S.bGround || S.Air > 0) In.Bal = Clamp(-(S.Phi * 4 + S.DPhi * 1.5), -1, 1);
			if (bNext) { ++Current; Stage = 0; bHasLast = false; }
		}
		for (const Timed& T : Keys)
		{
			if (Clock < T.T0 || Clock >= T.T1) continue;
			if (T.Key == EKey::Go) In.bGo = true;
			else if (T.Key == EKey::Brake) In.bBrake = true;
			else if (T.Key == EKey::Jump) In.bJump = true;
			else if (T.Key == EKey::Steer) In.Steer = T.Value;
			else In.Bal = T.Value;
		}
		Clock += Dt;
		return In;
	}

	bool Script::Finished(const Sim& S) const
	{
		return Clock >= End || S.bDone;
	}

	const char* Script::Header()
	{
		return "cuadro,paso,t,x,y,z,yaw,vx,vy,vz,v,inclinacion,vel_inclinacion,carga,suelo,estado,caidas,control,apoyo,rodar,frenar,saltar,girar,equilibrio,eventos\n";
	}

	std::string Script::Row(const Sim& S, long Frame, long StepIndex, size_t FirstEvent, const Input& In)
	{
		static const char* const Names[] = {"carga", "salto", "aterriza", "golpe", "cae", "porrazo", "perdido", "vacio", "reaparece", "levanta", "quesito", "control", "meta"};
		static const char* const States[] = {"juega", "cae", "vacio"};
		char Text[512];
		std::snprintf(Text, sizeof(Text), "%ld,%ld,%.4f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%.6f,%.5f,%.4f,%d,%s,%d,%d,%d,%d,%d,%d,%.3f,%.3f,",
			Frame, StepIndex, (StepIndex + 1) * FixedDt, S.X, S.Y, S.Z, S.Yaw, S.VX, S.VY, S.VZ, S.V, S.Phi, S.DPhi, S.Charge, S.bGround ? 1 : 0,
			States[static_cast<int>(S.State)], S.Falls, S.CheckIndex, S.On, In.bGo ? 1 : 0, In.bBrake ? 1 : 0, In.bJump ? 1 : 0, In.Steer, In.Bal);
		std::string Out = Text;
		for (size_t I = FirstEvent; I < S.Events.size(); ++I)
		{
			std::snprintf(Text, sizeof(Text), "%s%s:%.4f", I > FirstEvent ? " " : "", Names[static_cast<int>(S.Events[I].Type)], S.Events[I].Value);
			Out += Text;
		}
		return Out + "\n";
	}
}
