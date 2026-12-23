// Muchas carreras de simulados fuera del motor, con vigilante. Uso: carreras <nivel.txt> <guion> <cuántas> [corredores] [semilla inicial]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <random>
#include "RCCore/RCRace.h"
#include "RCCore/RCScript.h"
#include "RCCore/RCWatch.h"
#include "mundo.h"

// Sigue el guion y, al reaparecer, lo retoma desde el control. Cada corredor tiene su velocidad y su pulso
struct Runner
{
	struct Line { std::string Order; double Z; bool bPlace; };
	std::vector<Line> Lines; Script Run; double Still = 0; double Pace = 1, Hand = 0.1; std::mt19937* Gen = nullptr;
	Runner(const char* File, std::mt19937& G) : Gen(&G)
	{
		std::uniform_real_distribution<double> U(0, 1); Pace = 0.88 + U(G) * 0.2;
		std::ifstream In(File); std::string Text;
		while (std::getline(In, Text))
		{
			std::istringstream S(Text); std::string K; double X = 0, Z = 0; S >> K >> X >> Z;
			if (K == "ir" || K == "salto" || K == "parar" || K == "esperar" || K == "mirar" || K == "brinco") Lines.push_back({Text, Z, K == "ir" || K == "salto"});
		}
		From(1e9);
	}
	void From(double Z)
	{
		std::uniform_real_distribution<double> U(0, 1); std::string Text = "nivel x\nfin 999\n"; bool bOn = false;
		for (const Line& L : Lines)
		{
			if (!bOn && !(L.bPlace && L.Z < Z - 0.6)) continue;
			bOn = true; std::istringstream S(L.Order); std::string K; S >> K;
			if (!L.bPlace) { Text += L.Order + "\n"; continue; }
			double X, Q, V, C = 0; S >> X >> Q >> V >> C; const double Noise = 1 + (U(*Gen) + U(*Gen) + U(*Gen) - 1.5) * Hand;
			Text += K + " " + std::to_string(X) + " " + std::to_string(Q) + " " + std::to_string(V * Pace);
			if (K == "salto") Text += " " + std::to_string(std::min(1.0, C / std::min(1.0, 0.5 + Pace / 2) * Noise));
			Text += "\n";
		}
		std::string Error; Run = Script(); if (!Run.Load(Text, Error)) { std::printf("%s\n", Error.c_str()); std::exit(2); }
	}
};

int main(int Argc, char** Argv)
{
	const int Total = std::atoi(Argv[3]); int Failed = 0;
	for (int N = Argc > 4 ? std::atoi(Argv[4]) : 2; N <= (Argc > 4 ? std::atoi(Argv[4]) : 4); ++N)
	{
		int Home = 0, Falls = 0, Lead = 0, Lift = 0, Hits = 0, Wins[4] = {}, Open = 0; double First = 0, Last = 0, Gap = 0; long Bad = 0, Steps = 0, GapN = 0; std::string Why;
		std::vector<Respawn> Lost;
		for (int G = 0; G < Total; ++G)
		{
			World W = LoadWorld(Argv[1]); std::mt19937 Gen(static_cast<unsigned>((G + (Argc > 5 ? std::atoi(Argv[5]) : 0)) * 31 + N)); std::uniform_real_distribution<double> U(0, 1);
			const auto Rand = [&] { return std::min(U(Gen), 0.999999); };
			Race R(W, std::vector<EWheel>(static_cast<size_t>(N), EWheel::Queso), std::vector<bool>(static_cast<size_t>(N), true), Rand);
			std::vector<Runner> Pilots; for (int I = 0; I < N; ++I) Pilots.emplace_back(Argv[2], Gen);
			std::vector<Watch> Eyes(static_cast<size_t>(N) + 1);
			while (!R.bDone && R.T < 300)
			{
				std::vector<Input> In;
				for (size_t I = 0; I < Pilots.size(); ++I)
				{
					Sim& S = *R.Sims[I];
					for (const Event& E : S.Events) if (E.Type == EEvent::Respawn) Pilots[I].From(S.CP.Z);
					// atascado 7 s (un empujón le estropeó la maniobra): retoma desde donde está
					Sim& Q = S; Runner& P = Pilots[I]; P.Still = R.T > 0 && Q.V < 0.4 && Q.State == EState::Play ? P.Still + FixedDt : 0; if (P.Still > 7) { P.Still = 0; P.From(Q.Z); }
					S.Events.clear(); In.push_back(R.T < 0 ? Input() : Pilots[I].Run.Next(S, FixedDt));
				}
				R.Events.clear(); R.Step(FixedDt, In);
				for (size_t I = 0; I < Pilots.size(); ++I)
				{
					const bool bPushed = std::any_of(R.Events.begin(), R.Events.end(), [&](const RaceEvent& E) { return E.Type == ERaceEvent::Stomp && E.A == static_cast<int>(I); });
					Eyes[I].Step(*R.Sims[I], 0, bPushed);
				}
				Eyes.back().Movers(W, FixedDt);
				for (const RaceEvent& E : R.Events) { Lead += E.Type == ERaceEvent::Lead; Lift += E.Type == ERaceEvent::Lift; Hits += E.Type == ERaceEvent::Hit; }
				if (R.Left < 0 && R.T > 3) { const auto O = R.Order(); Gap += R.Progress(O.front()) - R.Progress(O.back()); ++GapN; }
			}
			if (!R.bDone) ++Open;
			double Best = 999, Worst = 0; const int Win = R.Order().front(); ++Wins[Win];
			for (int I = 0; I < N; ++I) { const double F = R.Finish[static_cast<size_t>(I)]; if (F >= 0) { ++Home; Best = std::min(Best, F); Worst = std::max(Worst, F); } else { Worst = std::max(Worst, R.T); const Sim& S = *R.Sims[static_cast<size_t>(I)]; Lost.push_back({S.X, S.Y, S.Z}); } Falls += R.Sims[static_cast<size_t>(I)]->Falls; }
			First += Best; Last += Worst;
			for (const Watch& E : Eyes) { if (E.Bad()) { ++Bad; if (Why.empty()) Why = "carrera " + std::to_string(G) + ": " + E.Report(); } Steps += E.Steps; }
		}
		std::printf("%d: %d carreras, abiertas %d, llegan %.0f%%, 1o %.1f s, ultimo %.1f s, caidas c/u %.2f, cambios de lider %.1f, ayudas %.1f, choques %.1f, separacion %.0f m, ganan %d/%d/%d/%d, vigilante %ld malos de %ld pasos %s\n",
			N, Total, Open, 100.0 * Home / (N * Total), First / Total, Last / Total, 1.0 * Falls / (N * Total), 1.0 * Lead / Total, 1.0 * Lift / Total, 1.0 * Hits / Total, Gap / static_cast<double>(std::max(1L, GapN)), Wins[0], Wins[1], Wins[2], Wins[3], Bad, Steps, Why.c_str());
		if (Lost.size()) { std::printf("  sin llegar en:"); for (size_t I = 0; I < std::min<size_t>(10, Lost.size()); ++I) std::printf(" (%.1f %.1f %.1f)", Lost[I].X, Lost[I].Y, Lost[I].Z); std::printf("\n"); }
		Failed += Bad > 0 || Open > 0;
	}
	return Failed ? 1 : 0;
}
