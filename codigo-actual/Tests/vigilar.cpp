// Vigila la física en todos los niveles: rutas, teclas al azar, ratones en el mismo mundo y partidas. Uso: vigilar <niveles> <guion del primero> <guion de los demás> guion...
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <memory>
#include <random>
#include "RCCore/RCDuelBot.h"
#include "RCCore/RCScript.h"
#include "RCCore/RCWatch.h"
#include "mundo.h"

static std::string Dir;
static int Failed = 0;
static std::string Read(const char* File) { std::ifstream In(File, std::ios::binary); return {std::istreambuf_iterator<char>(In), std::istreambuf_iterator<char>()}; }
static void Show(const std::string& Name, const Watch& R) { std::printf("%s %s: %s\n", R.Bad() ? "MAL" : "bien", Name.c_str(), R.Report().c_str()); Failed += R.Bad() ? 1 : 0; }
static void Add(Watch& A, const Watch& B)
{
	A.Steps += B.Steps; A.Floating += B.Floating; A.Inside += B.Inside; A.Rising += B.Rising; A.Sunk += B.Sunk; A.Fast += B.Fast;
	A.WorstGap = std::max(A.WorstGap, B.WorstGap); A.WorstDepth = std::max(A.WorstDepth, B.WorstDepth); if (A.First.empty()) A.First = B.First;
}

static void Route(const char* File)
{
	Script Run; std::string Error;
	if (!Run.Load(Read(File), Error)) { std::printf("MAL %s %s\n", File, Error.c_str()); ++Failed; return; }
	World W = LoadWorld(Dir + "/" + Run.Level + ".txt");
	Sim S(W, Run.Wheel, Run.bEasy); S.T = Run.Phase; if (Run.bSpawn) S.Spawn(Run.SpawnAt);
	Watch R;
	while (!Run.Finished(S)) { S.Events.clear(); S.Step(FixedDt, Run.Next(S, FixedDt)); R.Step(S, 0); R.Movers(W, FixedDt); }
	std::string Name = File; Name = Name.substr(Name.find_last_of("/\\") + 1);
	if (R.Bad()) Show(Name, R); // las rutas sanas se resumen abajo
	static int Fine = 0; if (!R.Bad()) ++Fine;
	std::printf("%s", R.Bad() ? "" : "."); std::fflush(stdout);
}

// Teclas al azar desde la salida y desde cada control, con las 4 ruedas, asistido y real
static void Monkey(const std::string& Level)
{
	Watch All; int Falls = 0;
	const size_t Places = LoadWorld(Dir + "/" + Level + ".txt").Checks.size() + 1;
	for (size_t Place = 0; Place < Places; ++Place)
		for (int Seed = 0; Seed < 24; ++Seed)
		{
			World W = LoadWorld(Dir + "/" + Level + ".txt");
			std::mt19937 G(static_cast<unsigned>(Seed * 131 + Place)); std::uniform_real_distribution<double> U(0, 1);
			Sim S(W, static_cast<EWheel>(Seed % 4), Seed % 8 < 4);
			if (Place > 0) { S.CP = W.Checks[Place - 1]; S.Spawn(S.CP); }
			Watch R; Input In; double Left = 0;
			for (int I = 0; I < 120 * 60; ++I)
			{
				if ((Left -= FixedDt) <= 0) { Left = 0.1 + U(G) * 1.1; In.bGo = U(G) < 0.7; In.bBrake = !In.bGo && U(G) < 0.6; In.bJump = U(G) < 0.45; In.Steer = U(G) < 0.5 ? 0 : U(G) * 2 - 1; In.Bal = U(G) < 0.7 ? 0 : U(G) * 2 - 1; }
				S.Events.clear(); S.Step(FixedDt, In); R.Step(S, 0); R.Movers(W, FixedDt);
			}
			Falls += S.Falls; Add(All, R);
		}
	Show("al azar en " + Level + " (" + std::to_string(Places * 24) + " min, " + std::to_string(Falls) + " caidas)", All);
}

// Varios ratones en el mismo París, cada uno con su física y su piloto; salen con 4 s de diferencia
static void Shared(const char* File, const char* Others, int Count)
{
	std::string Error; std::vector<Script> Runs(static_cast<size_t>(Count));
	for (size_t I = 0; I < Runs.size(); ++I) Runs[I].Load(Read(I ? Others : File), Error);
	World W = LoadWorld(Dir + "/paris.txt"); std::vector<std::unique_ptr<Sim>> Sims; std::vector<Watch> R(static_cast<size_t>(Count) + 1);
	for (int I = 0; I < Count; ++I) Sims.push_back(std::make_unique<Sim>(W, EWheel::Queso, true));
	for (auto& S : Sims) W.Sims.push_back(S.get());
	const auto Going = [&] { for (int I = 0; I < Count; ++I) if (!Runs[static_cast<size_t>(I)].Finished(*Sims[static_cast<size_t>(I)])) return true; return false; };
	double T = 0;
	for (; Going() && T < 300; T += FixedDt)
	{
		for (auto& S : Sims) S->Events.clear();
		for (size_t I = 0; I < Sims.size(); ++I) Sims[I]->Step(FixedDt, T < 4.0 * static_cast<double>(I) ? Input() : Runs[I].Next(*Sims[I], FixedDt));
		for (size_t I = 0; I < Sims.size(); ++I) R[I].Step(*Sims[I], 0);
		R.back().Movers(W, FixedDt);
	}
	std::string Ends; Watch All;
	for (auto& S : Sims) { Ends += (S->bDone ? " meta " : " SIN META ") + std::to_string(S->Time).substr(0, 5) + "s/" + std::to_string(S->Falls) + " caidas"; if (!S->bDone) ++Failed; }
	for (const Watch& One : R) Add(All, One);
	Show("Paris compartido con " + std::to_string(Count) + Ends, All);
}

static void Games(int Count, int Total)
{
	Watch All;
	for (int G = 0; G < Total; ++G)
	{
		World W = LoadWorld(Dir + "/plaza.txt"); std::vector<Arch> Arches; std::vector<Respawn> Starts; std::ifstream In(Dir + "/madrid.txt");
		for (std::string Line; std::getline(In, Line);)
		{
			std::istringstream S(Line); std::string K; S >> K;
			if (K == "spawn") { Respawn P; S >> P.X >> P.Y >> P.Z >> P.Yaw; Starts.push_back(P); }
			else if (K == "arch") { Arch A; S >> A.X >> A.Y >> A.Z >> A.R; Arches.push_back(A); }
		}
		std::mt19937 Gen(static_cast<unsigned>(G * 7 + Count)); std::uniform_real_distribution<double> U(0, 1); const auto Rand = [&] { return std::min(U(Gen), 0.999999); };
		Duel D(W, Arches, Starts, std::vector<EWheel>(static_cast<size_t>(Count), EWheel::Queso), Rand);
		std::vector<DuelBot> Bots; for (int I = 0; I < Count; ++I) Bots.emplace_back(I, Rand);
		std::vector<Watch> R(static_cast<size_t>(Count));
		while (!D.bDone && D.T < 600)
		{
			std::vector<Input> Keys; for (auto& B : Bots) Keys.push_back(B.Next(D, FixedDt));
			D.Events.clear(); for (auto& S : D.Sims) S->Events.clear();
			D.Step(FixedDt, Keys);
			for (int I = 0; I < Count; ++I)
			{
				const bool bPushed = std::any_of(D.Events.begin(), D.Events.end(), [&](const DuelEvent& E) { return E.Type == EDuelEvent::Stomp && E.A == I; });
				R[static_cast<size_t>(I)].Step(*D.Sims[static_cast<size_t>(I)], 0, bPushed);
			}
		}
		for (const Watch& One : R) Add(All, One);
	}
	Show("Plaza Mayor, " + std::to_string(Total) + " partidas de " + std::to_string(Count), All);
}

int main(int Argc, char** Argv)
{
	Dir = Argv[1];
	for (int I = 4; I < Argc; ++I) Route(Argv[I]);
	std::printf(" %d rutas\n", Argc - 4);
	for (const char* Level : {"nubes", "cocina", "paris"}) Monkey(Level);
	for (int Count = 1; Count <= 4; ++Count) Shared(Argv[2], Argv[3], Count);
	for (int Count = 2; Count <= 4; ++Count) Games(Count, 60);
	std::printf("%s\n", Failed ? "HAY FALLOS" : "TODO BIEN");
	return Failed ? 1 : 0;
}