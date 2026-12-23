#include "RCUI/RCRaceFeed.h"

#include <algorithm>
#include <cmath>

void FRCRaceFeed::Begin(int Players)
{
	Lifted.assign(static_cast<size_t>(Players), 0.0);
	Fade = Still = Help = Lifted;
}

void FRCRaceFeed::Step(const rc::Race& Race, double Dt)
{
	if (Lifted.size() != Race.Sims.size()) Begin(Race.Count());
	for (size_t Index = 0; Index < Lifted.size(); ++Index)
	{
		Lifted[Index] = std::max(0.0, Lifted[Index] - Dt);
		// la tecla de volver se recuerda al quedar tumbado, o tras 8 s quieto (más de lo que tarda una cesta)
		const rc::Sim& Sim = *Race.Sims[Index];
		Still[Index] = Race.T > 0 && Sim.State == rc::EState::Play && !Sim.bDone && std::fabs(Sim.V) < 0.3 ? Still[Index] + Dt : 0;
		if (Sim.State == rc::EState::Void || Sim.bDone) Help[Index] = 0;
		else if (Sim.State == rc::EState::Fall || Still[Index] > 8) Help[Index] = 1.5;
		else Help[Index] = std::max(0.0, Help[Index] - Dt);
		const double To = Race.Sims[Index]->State == rc::EState::Void ? 1 : 0, Move = 3.6 * Dt; // el mismo ritmo que con un jugador
		Fade[Index] += std::min(Move, std::max(-Move, To - Fade[Index]));
	}
	for (const rc::RaceEvent& Event : Race.Events)
	{
		if (Event.Type == rc::ERaceEvent::Lift && Event.A >= 0) Lifted[static_cast<size_t>(Event.A)] = 2.6;
	}
}

void FRCRaceFeed::Fill(const rc::Race& Race, const rc::World& World, rcui::RaceView& Out) const
{
	Out.bActive = true;
	Out.bDone = Race.bDone;
	Out.T = Race.T;
	Out.Left = Race.Left;
	Out.LastCall = Race.Rules.LastCall;
	Out.Route = {{World.Start.X, World.Start.Y, World.Start.Z}};
	for (const rc::Respawn& Check : World.Checks) Out.Route.push_back({Check.X, Check.Y, Check.Z});
	if (World.Finish.bValid) Out.Route.push_back({World.Finish.X, World.Finish.Y, World.Finish.Z});
	double Total = 0; // los mismos metros que cuenta Race::Progress
	for (size_t Index = 1; Index < Out.Route.size(); ++Index) Total += std::hypot(Out.Route[Index].X - Out.Route[Index - 1].X, Out.Route[Index].Z - Out.Route[Index - 1].Z);

	Out.Players.resize(Race.Sims.size());
	const std::vector<int> Order = Race.Order();
	for (size_t Place = 0; Place < Order.size(); ++Place) Out.Players[static_cast<size_t>(Order[Place])].Place = static_cast<int>(Place);
	for (size_t Index = 0; Index < Race.Sims.size(); ++Index)
	{
		const rc::Sim& Sim = *Race.Sims[Index];
		rcui::RacePlayer& Player = Out.Players[Index];
		Player.At = Race.Finish[Index] >= 0 ? 1 : Total > 0 ? Race.Progress(static_cast<int>(Index)) / Total : 0;
		Player.Finish = Race.Finish[Index];
		Player.Spot = {Sim.X, Sim.Y, Sim.Z};
		Player.Lean = Sim.Phi / Sim.LeanLimit();
		Player.Charge = Sim.State == rc::EState::Play && Sim.bCharging ? Sim.Charge : -1;
		Player.bMeter = Sim.State == rc::EState::Play && !Sim.bDone;
		Player.bRetry = Index < Help.size() && Help[Index] > 0 && !Race.bDone;
		Player.Lifted = Index < Lifted.size() ? Lifted[Index] : 0;
		Player.Fade = Index < Fade.size() ? Fade[Index] : 0;
	}
}
