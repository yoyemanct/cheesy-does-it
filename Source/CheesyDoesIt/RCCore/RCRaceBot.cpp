#include "RCCore/RCRaceBot.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace rc
{
	RaceBot::RaceBot(const std::string& Route, int Player, std::function<double()> InRandom) : Random(std::move(InRandom))
	{
		Pace = 0.88 + Random() * 0.2;
		Lane = (Player - 1.5) * 0.35; // cada uno por su lado: si todos apuntan al mismo punto se amontonan
		Ahead.Load(Route);
		Ahead.Tune(Pace, Lane, Random);
		if (Ahead.IsReady()) return;
		std::istringstream In(Route);
		for (std::string Text; std::getline(In, Text);)
		{
			std::istringstream S(Text);
			std::string Word;
			double X = 0, Z = 0;
			S >> Word >> X >> Z;
			const bool bPlace = Word == "ir" || Word == "salto";
			if (bPlace || Word == "parar" || Word == "esperar" || Word == "mirar" || Word == "brinco") Lines.push_back({Text, Z, bPlace});
		}
		From(1e9);
	}

	// Rehace la ruta desde la primera orden que queda por delante de Z (los recorridos avanzan hacia -Z)
	void RaceBot::From(double Z)
	{
		std::ostringstream Text;
		Text << "nivel ruta\nfin 100000\n";
		Waits.assign(3, false);
		bool bOn = false;
		for (const Line& L : Lines)
		{
			if (!bOn && !(L.bPlace && L.Z < Z - 0.6)) continue;
			bOn = true;
			Waits.push_back(!L.bPlace);
			if (!L.bPlace) { Text << L.Order << "\n"; continue; }
			std::istringstream S(L.Order);
			std::string Word;
			double X = 0, At = 0, Speed = 0, Charge = 0;
			S >> Word >> X >> At >> Speed >> Charge;
			Text << Word << " " << X + Lane << " " << At << " " << Speed * Pace;
			// quien corre más despacio carga un poco más; el pulso varía cerca de un 10 %
			if (Word == "salto") Text << " " << std::min(1.0, Charge / std::min(1.0, 0.5 + Pace / 2) * (1 + (Random() + Random() + Random() - 1.5) * 0.1));
			Text << "\n";
		}
		std::string Error;
		Run = Script();
		if (!Run.Load(Text.str(), Error)) Lines.clear();
	}

	Input RaceBot::Next(const Race& R, int Player, double Dt)
	{
		if (Ahead.IsReady()) return Ahead.Next(R, Player, Dt);
		const Sim& S = *R.Sims[static_cast<size_t>(Player)];
		for (const Event& E : S.Events)
			if (E.Type == EEvent::Respawn)
			{
				From(S.CP.Z);
				Still = Back = 0;
			}
		if (R.T < 0 || S.bDone || Lines.empty()) return {};
		// un empujón o un montón de ratones puede estropearle la maniobra: retrocede y la repite
		if (Back > 0)
		{
			if ((Back -= Dt) <= 0) From(S.Z);
			Input Reverse;
			Reverse.bBrake = true;
			Reverse.Bal = std::max(-1.0, std::min(1.0, -(S.Phi * 4 + S.DPhi * 1.5)));
			return Reverse;
		}
		const size_t At = static_cast<size_t>(Run.PilotLine());
		const bool bWaits = At < Waits.size() && Waits[At];
		Still = std::fabs(S.V) < 0.4 && S.State == EState::Play && At == Doing ? Still + Dt : 0;
		Doing = At;
		if (Still > (bWaits ? 13.0 : 1.6))
		{
			Still = 0;
			if (bWaits) From(S.Z);
			else Back = 0.8 + Random() * 1.4;
		}
		return Run.Next(S, Dt);
	}
}
