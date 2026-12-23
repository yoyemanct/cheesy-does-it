// Muchas partidas de simulados fuera del motor: comprueba que todas terminan y cuánto duran. Mundo: el txt que deja simular.ps1.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <random>
#include <sstream>
#include "RCCore/RCDuelBot.h"
int main(int Argc, char** Argv)
{
	rc::World W; std::vector<rc::Respawn> Starts; std::vector<rc::Arch> Arches; std::string Line;
	for (std::ifstream File(Argv[1]); std::getline(File, Line);)
	{
		std::istringstream S(Line); std::string K; S >> K;
		if (K == "floor") S >> W.Floor >> W.Drop;
		else if (K == "box" || K == "cyl") { rc::Collider C; int L = 0; if (K == "box") S >> C.X0 >> C.X1 >> C.Z0 >> C.Z1 >> C.Y0 >> C.Y1 >> C.Bot >> L; else { C.Shape = rc::EShape::Cylinder; S >> C.CX >> C.CZ >> C.R >> C.Y0 >> C.Y1 >> C.Bot >> L; } W.Cols.push_back(C); }
		else if (K == "spawn") { rc::Respawn P; S >> P.X >> P.Y >> P.Z >> P.Yaw; Starts.push_back(P); }
		else if (K == "arch") { rc::Arch A; S >> A.X >> A.Y >> A.Z >> A.R; Arches.push_back(A); }
	}
	const int Games = std::atoi(Argv[2]); const int Quiet = Argc>3?std::atoi(Argv[3]):0;
	for (int N = 2; N <= 4; ++N)
	{
		std::vector<double> Times; std::vector<int> Wins(4); int Open = 0;
		for (int G = 0; G < Games; ++G)
		{
			std::mt19937 Gen(static_cast<unsigned>(G * 7 + N)); std::uniform_real_distribution<double> U(0, 1); const auto R = [&] { return std::min(U(Gen), 0.999999); };
			rc::Duel D(W, Arches, Starts, std::vector<rc::EWheel>(static_cast<size_t>(N), rc::EWheel::Queso), R);
			std::vector<rc::DuelBot> Bots; for (int I = 0; I < N; ++I) Bots.emplace_back(I, R);
			while (!D.bDone && D.T < 400) { std::vector<rc::Input> In; for (auto& B : Bots) In.push_back(B.Next(D, rc::FixedDt)); for(int q=0;q<Quiet;++q) if((int)In.size()-1-q>=1 && N>=3) In[In.size()-1-q]=rc::Input(); D.Step(rc::FixedDt, In); D.Events.clear(); for (auto& S : D.Sims) S->Events.clear(); }
			if (D.bDone) { Times.push_back(D.T); ++Wins[static_cast<size_t>(D.Winner)]; } else ++Open;
		}
		std::sort(Times.begin(), Times.end());
		std::printf("%d jugadores: %d partidas, sin terminar en 600 s: %d, mediana %.0f s, 95%% %.0f s, maximo %.0f s, ganan %d/%d/%d/%d\n", N, Games, Open, Times.empty()?0:Times[Times.size()/2], Times.empty()?0:Times[Times.size()*95/100], (Times.empty()?0:Times.back()), Wins[0], Wins[1], Wins[2], Wins[3]);
	}
}