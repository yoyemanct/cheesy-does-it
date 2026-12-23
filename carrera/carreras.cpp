// Muchas carreras de simulados fuera del motor, con vigilante. Uso: carreras <nivel.txt> <guion> <cuántas> [corredores] [semilla inicial] [opciones: n = equilibrio normal, m = mismo mundo para todas, como la revancha, v = piden volver al control]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <random>
#include "RCCore/RCRaceBot.h"
#include "RCCore/RCWatch.h"
#include "mundo.h"

int main(int Argc, char** Argv)
{
	std::ifstream File(Argv[2]); const std::string Route((std::istreambuf_iterator<char>(File)), {}); const int Total = std::atoi(Argv[3]); int Failed = 0;
	const std::string Mode = Argc > 6 ? Argv[6] : ""; const auto Has = [&](char C) { return Mode.find(C) != std::string::npos; }; World Same = LoadWorld(Argv[1]);
	for (int N = Argc > 4 ? std::atoi(Argv[4]) : 2; N <= (Argc > 4 ? std::atoi(Argv[4]) : 4); ++N)
	{
		int Home = 0, Falls = 0, Lead = 0, Lift = 0, Hits = 0, Wins[4] = {}, Open = 0; double First = 0, Last = 0, Gap = 0; long Bad = 0, Steps = 0, GapN = 0; std::string Why;
		std::vector<Respawn> Lost;
		for (int G = 0; G < Total; ++G)
		{
			World Fresh; if (!Has('m')) Fresh = LoadWorld(Argv[1]); World& W = Has('m') ? Same : Fresh; for (Bit& B : W.Bits) B.bGot = false; std::mt19937 Gen(static_cast<unsigned>((G + (Argc > 5 ? std::atoi(Argv[5]) : 0)) * 31 + N)); std::uniform_real_distribution<double> U(0, 1);
			const auto Rand = [&] { return std::min(U(Gen), 0.999999); };
			Race R(W, std::vector<EWheel>(static_cast<size_t>(N), EWheel::Queso), std::vector<bool>(static_cast<size_t>(N), !Has('n')), Rand);
			std::vector<RaceBot> Pilots; for (int I = 0; I < N; ++I) Pilots.emplace_back(Route, I, Rand);
			std::vector<Watch> Eyes(static_cast<size_t>(N) + 1);
			while (!R.bDone && R.T < 300)
			{
				std::vector<Input> In; if (Has('v') && R.T > 1 && U(Gen) < 0.0002) R.Retry(static_cast<int>(U(Gen) * 0.999 * N));
				for (size_t I = 0; I < Pilots.size(); ++I)
				{
					In.push_back(Pilots[I].Next(R, static_cast<int>(I), FixedDt)); R.Sims[I]->Events.clear();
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
