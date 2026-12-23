#include "RCCore/RCRace.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include "RCCore/RCBump.h"

namespace rc
{
	Race::Race(World& InWorld, const std::vector<EWheel>& Wheels, const std::vector<bool>& Easy, std::function<double()> InRandom, RaceRules InRules)
		: Rules(InRules), W(&InWorld), Random(std::move(InRandom))
	{
		Path.push_back(W->Start);
		Path.insert(Path.end(), W->Checks.begin(), W->Checks.end());
		if (W->Finish.bValid) Path.push_back({W->Finish.X, W->Finish.Y, W->Finish.Z});
		Along.push_back(0);
		for (size_t I = 1; I < Path.size(); ++I) Along.push_back(Along.back() + Hypot(Path[I].X - Path[I - 1].X, Path[I].Z - Path[I - 1].Z));

		W->Sims.clear();
		W->bTimetable = true;
		for (size_t I = 0; I < Wheels.size(); ++I) Sims.push_back(std::make_unique<Sim>(*W, Wheels[I], I < Easy.size() && Easy[I]));
		// los puestos se sortean: los de delante salen con algo de ventaja
		std::vector<Respawn> Slots = Grid();
		for (size_t I = Slots.size(); I > 1; --I) std::swap(Slots[I - 1], Slots[static_cast<size_t>(Random() * static_cast<double>(I))]);
		for (size_t I = 0; I < Sims.size(); ++I)
		{
			Sims[I]->CP = Slots[I];
			Sims[I]->Spawn(Slots[I]);
			W->Sims.push_back(Sims[I].get());
		}
		Finish.assign(Sims.size(), -1);
		Ghost.assign(Sims.size(), 0);
		Lost.assign(Sims.size(), 0);
		T = -Rules.Ready;
	}

	Race::~Race()
	{
		W->Sims.clear();
		W->bTimetable = false;
	}

	// Dos filas de dos mirando a la pista. Si el suelo de la salida es más chico, se juntan
	std::vector<Respawn> Race::Grid()
	{
		const Respawn& S = W->Start;
		const double FX = std::sin(S.Yaw), FZ = -std::cos(S.Yaw), RX = -FZ, RZ = FX;
		std::vector<Respawn> Slots;
		for (double Scale = 1; Scale > 0.35; Scale -= 0.15)
		{
			Slots.clear();
			bool bFits = true;
			for (size_t I = 0; I < Sims.size(); ++I)
			{
				const double Side = (I % 2 ? 1.7 : -1.7) * Scale, Back = I < 2 ? 0 : 2.6 * Scale;
				Respawn At = S;
				At.X += RX * Side - FX * Back;
				At.Z += RZ * Side - FZ * Back;
				bFits = bFits && std::fabs(Sims[I]->Support(At.X, At.Z, S.Y + 0.3) - S.Y) < 0.3;
				Slots.push_back(At);
			}
			if (bFits) break;
		}
		return Slots;
	}

	double Race::Progress(int Player) const
	{
		const Sim& S = *Sims[static_cast<size_t>(Player)];
		const size_t From = std::min(static_cast<size_t>(S.CheckIndex + 1), Path.size() - 1);
		if (S.bDone || From + 1 >= Path.size()) return Along.back();
		const Respawn &A = Path[From], &B = Path[From + 1];
		const double DX = B.X - A.X, DZ = B.Z - A.Z, Long = Along[From + 1] - Along[From];
		if (Long < 1e-6) return Along[From];
		const double Part = ((S.X - A.X) * DX + (S.Z - A.Z) * DZ) / (Long * Long);
		return Along[From] + std::max(0.0, std::min(1.0, Part)) * Long;
	}

	std::vector<int> Race::Order() const
	{
		std::vector<int> List(Sims.size());
		std::iota(List.begin(), List.end(), 0);
		std::stable_sort(List.begin(), List.end(), [this](int A, int B)
		{
			const double FA = Finish[static_cast<size_t>(A)], FB = Finish[static_cast<size_t>(B)];
			if (FA >= 0 || FB >= 0) return FA >= 0 && (FB < 0 || FA < FB);
			return Progress(A) > Progress(B);
		});
		return List;
	}

	// El último, muy atrás, reaparece un control más adelante: así sigue en la pelea y no corre solo
	void Race::Lift(size_t Player)
	{
		const std::vector<int> Now = Order();
		if (Sims.size() < 2 || Now.back() != static_cast<int>(Player)) return;
		const double First = Progress(Now.front());
		Sim& S = *Sims[Player];
		const size_t Next = static_cast<size_t>(S.CheckIndex + 1);
		if (First - Progress(static_cast<int>(Player)) <= Rules.Behind || Next >= W->Checks.size() || Along[Next + 1] >= First - Rules.Margin) return;
		S.CheckIndex = static_cast<int>(Next);
		S.CP = W->Checks[Next];
		S.Spawn(S.CP);
		Events.push_back({ERaceEvent::Lift, static_cast<int>(Player), -1, static_cast<double>(Next)});
	}

	void Race::Retry(int Player)
	{
		Sim& S = *Sims[static_cast<size_t>(Player)];
		if (bDone || T < 0 || S.bDone || S.State == EState::Void) return;
		if (S.State == EState::Play && Lost[static_cast<size_t>(Player)] <= 0) ++S.Falls; // tumbado o en el tejado ya se había contado
		Lost[static_cast<size_t>(Player)] = 0;
		S.Spawn(S.CP);
		S.Events.push_back({EEvent::Respawn});
		Ghost[static_cast<size_t>(Player)] = Rules.Ghost;
		Lift(static_cast<size_t>(Player));
	}

	// Un tejado sin salida (bLost) devuelve al ratón solo, igual que con un jugador
	void Race::Roofs(size_t Player, double Dt)
	{
		Sim& S = *Sims[Player];
		double& Wait = Lost[Player];
		if (S.bDone || S.State == EState::Void) { Wait = 0; return; }
		if (Wait <= 0)
		{
			if (!S.bGround || S.On < 0 || !W->Cols[static_cast<size_t>(S.On)].bLost) return;
			if (S.State == EState::Play) ++S.Falls;
			Wait = 0.75;
			return;
		}
		if ((Wait -= Dt) > 0) return;
		Wait = 0;
		S.Spawn(S.CP);
		S.Events.push_back({EEvent::Respawn});
	}

	void Race::Step(double Dt, const std::vector<Input>& In)
	{
		const bool bWaiting = T < 0;
		T += Dt;
		if (bWaiting && T >= 0)
		{
			std::fill(Ghost.begin(), Ghost.end(), Rules.Ghost); // en la salida van apretados
			Events.push_back({ERaceEvent::Go});
		}
		for (size_t I = 0; I < Sims.size(); ++I)
		{
			Sim& S = *Sims[I];
			const size_t Seen = S.Events.size();
			S.Step(Dt, bWaiting || bDone || S.bDone || I >= In.size() ? Input() : In[I]);
			Roofs(I, Dt);
			Ghost[I] = std::max(0.0, Ghost[I] - Dt);
			for (size_t E = Seen; E < S.Events.size(); ++E)
			{
				if (S.Events[E].Type != EEvent::Respawn) continue;
				Ghost[I] = Rules.Ghost;
				if (!bDone) Lift(I);
			}
		}

		std::vector<Sim*> Solid;
		std::vector<int> Who;
		for (size_t I = 0; I < Sims.size(); ++I)
			if (!Ghosted(static_cast<int>(I))) { Solid.push_back(Sims[I].get()); Who.push_back(static_cast<int>(I)); }
		Bumper::Contact(Solid, Rules.Bump, Random, [&](bool bStomp, size_t A, size_t B, double Value)
		{
			Events.push_back({bStomp ? ERaceEvent::Stomp : ERaceEvent::Hit, Who[A], Who[B], Value});
		});
		if (bDone || bWaiting) return;

		// quienes llegan en el mismo paso se ordenan por lo que entraron en la meta, no por su número
		std::vector<size_t> New;
		for (size_t I = 0; I < Sims.size(); ++I)
			if (Sims[I]->bDone && Finish[I] < 0) New.push_back(I);
		const auto Depth = [this](size_t I) { return Hypot(Sims[I]->X - W->Finish.X, Sims[I]->Z - W->Finish.Z); };
		std::sort(New.begin(), New.end(), [&](size_t A, size_t B) { return Depth(A) < Depth(B); });
		for (size_t K = 0; K < New.size(); ++K)
		{
			Finish[New[K]] = T + static_cast<double>(K) * 1e-6;
			Events.push_back({ERaceEvent::Finish, static_cast<int>(New[K]), -1, T});
			if (Left >= 0 || Sims.size() == 1) continue;
			Left = Rules.LastCall;
			Events.push_back({ERaceEvent::LastCall, -1, -1, Left});
		}

		const int First = Order().front();
		if (First != Leader)
		{
			Leader = First;
			Events.push_back({ERaceEvent::Lead, First});
		}
		const bool bAll = std::all_of(Finish.begin(), Finish.end(), [](double F) { return F >= 0; });
		if (Left >= 0) Left = std::max(0.0, Left - Dt);
		if (!bAll && Left != 0) return;
		bDone = true;
		Events.push_back({ERaceEvent::Over, First});
	}
}
