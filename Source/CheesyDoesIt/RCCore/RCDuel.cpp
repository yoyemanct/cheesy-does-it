#include "RCCore/RCDuel.h"
#include <algorithm>
#include <utility>
#include <cmath>

namespace rc
{
	static double DuelTurn(double A) { return std::atan2(std::sin(A), std::cos(A)); } // aparte de WrapAngle, para no depender del dibujo

	Input Steering(const Sim& S, double AX, double AZ, bool bJump)
	{
		Input In;
		In.bJump = bJump;
		if (Hypot(AX, AZ) < 0.25)
		{
			In.bBrake = S.V > 0.4 && !bJump;
			return In;
		}
		const double E = DuelTurn(std::atan2(AX, -AZ) - S.Yaw), Off = std::fabs(E);
		In.bGo = Off < 1.15;
		In.bBrake = Off > 1.15 && S.V > 1.6;
		In.Steer = Clamp(E * 3 - 0.35 * S.YawR, -1, 1);
		return In;
	}

	Duel::Duel(World& InWorld, std::vector<Arch> InArches, const std::vector<Respawn>& Starts, const std::vector<EWheel>& Wheels, std::function<double()> InRandom, DuelRules InRules)
		: Rules(InRules), Arches(std::move(InArches)), W(&InWorld), Random(std::move(InRandom))
	{
		W->TurnScale = Rules.Turn;
		W->AirPush = Rules.Air;
		W->Sims.clear();
		for (size_t I = 0; I < Wheels.size() && I < Starts.size(); ++I)
		{
			Sims.push_back(std::make_unique<Sim>(*W, Wheels[I], true));
			Sims.back()->CP = Starts[I];
			Sims.back()->Spawn(Starts[I]);
			Sims.back()->Events.clear();
		}
		for (const auto& S : Sims) W->Sims.push_back(S.get());
		Points.assign(Sims.size(), 0);
		Missed.assign(Sims.size(), 0);
		bFree.assign(Sims.size(), false);
	}

	Duel::~Duel()
	{
		W->Sims.clear();
		W->TurnScale = 1;
		W->AirPush = 1.1;
	}

	double Duel::Distance(const Sim& S, const Arch& A) const { return Hypot(A.X - S.X, A.Z - S.Z) + A.Y * 1.6; }

	void Duel::Open()
	{
		// sortea varias combinaciones y se queda con la de reparto más parejo; quien va 2 o más abajo queda algo más cerca
		const size_t Need = bTieBreak ? 1 : Sims.size() - 1;
		const int High = *std::max_element(Points.begin(), Points.end()), Low = *std::min_element(Points.begin(), Points.end()), Lead = High - Low;
		std::vector<int> Best;
		double BestScore = 1e9;
		for (int Try = 0; Try < 10; ++Try)
		{
			std::vector<int> Pool, Pick;
			for (int A = 0; A < static_cast<int>(Arches.size()); ++A)
				if (std::find(Last.begin(), Last.end(), A) == Last.end()) Pool.push_back(A);
			while (Pick.size() < Need && !Pool.empty())
			{
				const auto At = Pool.begin() + static_cast<std::ptrdiff_t>(Random() * static_cast<double>(Pool.size()));
				Pick.push_back(*At);
				Pool.erase(At);
			}
			double Near = 1e18, Far = -1e18, NearBehind = 1e18, NearAhead = 1e18;
			for (size_t I = 0; I < Sims.size(); ++I)
			{
				double D = 1e18;
				for (const int A : Pick) D = std::min(D, Distance(*Sims[I], Arches[static_cast<size_t>(A)]));
				Near = std::min(Near, D);
				Far = std::max(Far, D);
				double& Side = Points[I] == Low ? NearBehind : NearAhead;
				Side = std::min(Side, D);
			}
			const double Uneven = Lead > 1 ? std::fabs(NearBehind + Rules.Nearer * std::min(Rules.NearerCap, Lead - 1) - NearAhead) : Far - Near;
			const double Score = Uneven + std::max(0.0, 6 - Near) * 2;
			if (Score < BestScore) { BestScore = Score; Best = Pick; }
		}
		Lit = Best;
		bFree.assign(Sims.size(), true);
		if (bTieBreak) // solo los empatados se juegan el desempate
			for (size_t I = 0; I < Sims.size(); ++I) bFree[I] = Points[I] == High;
		SinceFirst = -1;
		++Round;
		Last = Best.size() * 2 <= Arches.size() ? Best : std::vector<int>();
		Events.push_back({EDuelEvent::Open});
	}

	void Duel::Step(double Dt, const std::vector<Input>& In)
	{
		T += Dt;
		for (size_t I = 0; I < Sims.size(); ++I) Sims[I]->Step(Dt, bDone || I >= In.size() ? Input() : In[I]);
		Contact();
		if (bDone) return;
		if (Lit.empty())
		{
			if ((Wait -= Dt) <= 0) Open();
			return;
		}
		// si dos llegan en el mismo paso, el arco es del que está más cerca; con la misma distancia, se turnan por ronda
		std::vector<std::pair<double, size_t>> Order;
		for (size_t K = 0; K < Sims.size(); ++K)
		{
			const size_t I = (K + static_cast<size_t>(Round)) % Sims.size();
			double Near = 1e18;
			for (const int A : Lit) Near = std::min(Near, Hypot(Arches[static_cast<size_t>(A)].X - Sims[I]->X, Arches[static_cast<size_t>(A)].Z - Sims[I]->Z));
			Order.push_back({Near, I});
		}
		std::stable_sort(Order.begin(), Order.end(), [](const auto& A, const auto& B) { return A.first < B.first; });
		for (const auto& Turn : Order)
		{
			const size_t I = Turn.second;
			const Sim& S = *Sims[I];
			if (!bFree[I] || S.State != EState::Play) continue;
			const auto Hit = std::find_if(Lit.begin(), Lit.end(), [&](int Index)
			{
				const Arch& A = Arches[static_cast<size_t>(Index)];
				return Hypot(A.X - S.X, A.Z - S.Z) < Rules.Reach && S.Y > A.Y - 0.35 && S.Y < A.Y + 1.6;
			});
			if (Hit == Lit.end()) continue;
			const int Worth = Rules.Rematch > 0 && Missed[I] >= Rules.Rematch ? 2 : 1;
			Points[I] += Worth;
			Missed[I] = 0;
			bFree[I] = false;
			Events.push_back({EDuelEvent::Point, static_cast<int>(I), *Hit, static_cast<double>(Worth)});
			Lit.erase(Hit);
			if (SinceFirst < 0) SinceFirst = 0;
			if (Lit.empty()) break;
		}
		// quien no llega (o soltó el mando) no puede dejar la ronda abierta para siempre
		if (SinceFirst >= 0 && !Lit.empty() && (SinceFirst += Dt) > Rules.Patience) Lit.clear();
		if (Lit.empty())
		{
			Wait = Rules.Pause;
			for (size_t J = 0; J < Sims.size(); ++J)
				if (bFree[J]) ++Missed[J];
			const auto Top = std::max_element(Points.begin(), Points.end());
			if (*Top >= Rules.Target)
			{
				if (std::count(Points.begin(), Points.end(), *Top) == 1)
				{
					bDone = true;
					Winner = static_cast<int>(Top - Points.begin());
					Events.push_back({EDuelEvent::Win, Winner});
					return;
				}
				bTieBreak = true;
				Events.push_back({EDuelEvent::Tie});
			}
			Events.push_back({EDuelEvent::Close});
		}
	}

	void Duel::Contact()
	{
		const double R = Rules.Bump;
		for (size_t I = 0; I < Sims.size(); ++I)
			for (size_t J = I + 1; J < Sims.size(); ++J)
			{
				Sim &A = *Sims[I], &B = *Sims[J];
				if (A.State == EState::Void || B.State == EState::Void) continue;
				double DX = B.X - A.X, DZ = B.Z - A.Z, D = Hypot(DX, DZ);
				const double DY = B.Y - A.Y;
				if (D >= R * 2 || std::fabs(DY) > 1.7) continue;
				if (D < 1e-4) { DX = 1; DZ = 0; D = 1; }
				if (std::fabs(DY) > 0.9)
				{
					// uno cae encima del otro: rebota y lo tumba
					const bool bTopIsB = DY > 0;
					Sim &Top = bTopIsB ? B : A, &Under = bTopIsB ? A : B;
					if (Top.VY < -1 && Top.State == EState::Play)
					{
						Top.VY = 6.2;
						Top.Y = std::max(Top.Y, std::min(Under.Y + 1.75, Top.Y + 0.1)); // sube de a poco: de golpe se veía como un salto en el aire
						Top.bGround = false;
						Top.bJumped = true;
						if (Under.State == EState::Play && Under.Grace <= 0)
						{
							Under.DPhi += (Random() < 0.5 ? -1 : 1) * 7;
							Under.Phi += Sign(Under.DPhi) * 0.3;
						}
						Events.push_back({EDuelEvent::Stomp, static_cast<int>(bTopIsB ? J : I), static_cast<int>(bTopIsB ? I : J)});
					}
					continue;
				}
				const double NX = DX / D, NZ = DZ / D, Pen = std::min((R * 2 - D) / 2, 0.06);
				A.X += -NX * Pen; A.Z += -NZ * Pen;
				B.X += NX * Pen; B.Z += NZ * Pen;
				A.Walls(); B.Walls(); // el empujón no puede dejar a nadie dentro de una pared
				const double VN = (A.VX - B.VX) * NX + (A.VZ - B.VZ) * NZ;
				if (VN <= 0) continue;
				const double Kick = VN * 0.85;
				A.VX -= NX * Kick; A.VZ -= NZ * Kick;
				B.VX += NX * Kick; B.VZ += NZ * Kick;
				if (VN <= 1.6) continue;
				// quien llegaba más rápido desequilibra más al otro
				const double FromA = A.VX * NX + A.VZ * NZ + Kick, FromB = -(B.VX * NX + B.VZ * NZ - Kick);
				const auto Unbalance = [](Sim& Q, double SX, double SZ, double M)
				{
					if (Q.State != EState::Play || Q.Grace > 0) return;
					const double Lateral = SX * std::cos(Q.Yaw) + SZ * std::sin(Q.Yaw);
					Q.DPhi += (Lateral >= 0 ? 1 : -1) * (0.35 + 0.65 * std::fabs(Lateral)) * M;
				};
				Unbalance(B, NX, NZ, std::min(5.2, std::max(0.3, FromA) * 0.75));
				Unbalance(A, -NX, -NZ, std::min(5.2, std::max(0.3, FromB) * 0.75));
				Events.push_back({EDuelEvent::Hit, static_cast<int>(I), static_cast<int>(J), VN});
			}
	}
}
