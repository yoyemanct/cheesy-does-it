// Vigila la física en todos los niveles: rutas, teclas al azar, ratones en el mismo mundo y partidas. Uso: vigilar <niveles> <carpeta Tests> guion...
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

// Varios ratones en el mismo nivel, cada uno con su física y su piloto; salen con Wait segundos de diferencia
static void Shared(const std::string& File, const std::string& Others, int Count, double Wait)
{
	std::string Error; std::vector<Script> Runs(static_cast<size_t>(Count));
	for (size_t I = 0; I < Runs.size(); ++I) if (!Runs[I].Load(Read((I ? Others : File).c_str()), Error)) { std::printf("MAL %s %s\n", File.c_str(), Error.c_str()); ++Failed; return; }
	World W = LoadWorld(Dir + "/" + Runs[0].Level + ".txt"); std::vector<std::unique_ptr<Sim>> Sims; std::vector<Watch> R(static_cast<size_t>(Count) + 1);
	for (int I = 0; I < Count; ++I) Sims.push_back(std::make_unique<Sim>(W, EWheel::Queso, true));
	for (auto& S : Sims) { S->T = Runs[0].Phase; W.Sims.push_back(S.get()); }
	const auto Going = [&] { for (int I = 0; I < Count; ++I) if (!Runs[static_cast<size_t>(I)].Finished(*Sims[static_cast<size_t>(I)])) return true; return false; };
	double T = 0;
	for (; Going() && T < 300; T += FixedDt)
	{
		for (auto& S : Sims) S->Events.clear();
		for (size_t I = 0; I < Sims.size(); ++I) Sims[I]->Step(FixedDt, T < Wait * static_cast<double>(I) ? Input() : Runs[I].Next(*Sims[I], FixedDt));
		for (size_t I = 0; I < Sims.size(); ++I) R[I].Step(*Sims[I], 0);
		R.back().Movers(W, FixedDt);
	}
	std::string Ends; Watch All;
	for (auto& S : Sims) { Ends += (S->bDone ? " meta " : " SIN META ") + std::to_string(S->Time).substr(0, 5) + "s/" + std::to_string(S->Falls) + " caidas"; if (!S->bDone) ++Failed; }
	for (const Watch& One : R) Add(All, One);
	Show(Runs[0].Level + " compartido con " + std::to_string(Count) + Ends, All);
}

// Las rutas del cielo son teclas grabadas y solo valen a su hora: el primero la recorre y los demás juegan al azar en el mismo mundo.
// Que el primero llegue igual que solo demuestra que los otros no le mueven las piezas
static void Mixed(const std::string& File, int Count)
{
	std::string Error, Ends; Watch All; double Alone = 0;
	for (int Seed = 0; Seed < (Count > 1 ? 24 : 1); ++Seed)
	{
		Script Run; if (!Run.Load(Read(File.c_str()), Error)) { std::printf("MAL %s %s\n", File.c_str(), Error.c_str()); ++Failed; return; }
		World W = LoadWorld(Dir + "/" + Run.Level + ".txt"); std::vector<std::unique_ptr<Sim>> Sims; std::vector<Watch> R(static_cast<size_t>(Count) + 1);
		std::mt19937 G(static_cast<unsigned>(Seed * 17 + Count)); std::uniform_real_distribution<double> U(0, 1);
		std::vector<Input> Keys(static_cast<size_t>(Count)); std::vector<double> Left(static_cast<size_t>(Count));
		for (int I = 0; I < Count; ++I)
		{
			Sims.push_back(std::make_unique<Sim>(W, I ? static_cast<EWheel>(Seed % 4) : Run.Wheel, I ? Seed % 8 < 4 : Run.bEasy));
			Sim& S = *Sims.back(); S.T = Run.Phase;
			if (I) { S.CP = W.Checks[static_cast<size_t>(Seed + I) % W.Checks.size()]; S.Spawn(S.CP); }
		}
		for (auto& S : Sims) W.Sims.push_back(S.get());
		while (!Run.Finished(*Sims[0]))
		{
			for (auto& S : Sims) S->Events.clear();
			Keys[0] = Run.Next(*Sims[0], FixedDt);
			for (size_t I = 1; I < Sims.size(); ++I) if ((Left[I] -= FixedDt) <= 0) { Left[I] = 0.1 + U(G) * 1.1; Input& In = Keys[I]; In.bGo = U(G) < 0.7; In.bBrake = !In.bGo && U(G) < 0.6; In.bJump = U(G) < 0.45; In.Steer = U(G) < 0.5 ? 0 : U(G) * 2 - 1; In.Bal = U(G) < 0.7 ? 0 : U(G) * 2 - 1; }
			for (size_t I = 0; I < Sims.size(); ++I) Sims[I]->Step(FixedDt, Keys[I]);
			for (size_t I = 0; I < Sims.size(); ++I) R[I].Step(*Sims[I], 0);
			R.back().Movers(W, FixedDt);
		}
		if (Seed == 0) Alone = Sims[0]->Time;
		if (!Sims[0]->bDone || Sims[0]->Falls || Sims[0]->Time != Alone) { ++Failed; Ends += " EL PRIMERO NO LLEGA IGUAL"; }
		for (const Watch& One : R) Add(All, One);
	}
	Show(File.substr(File.find_last_of("/\\") + 1, 6) + " ruta de " + std::to_string(Alone).substr(0, 5) + " s con " + std::to_string(Count) + " en el mismo mundo" + Ends, All);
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
	const std::string Tests = Argv[2];
	for (int I = 3; I < Argc; ++I) Route(Argv[I]);
	std::printf(" %d rutas\n", Argc - 3);
	for (const char* Level : {"nubes", "cocina", "paris", "cielo1", "cielo2", "cielo3", "relojero", "cueva", "puerto", "japon", "china", "abuela"}) Monkey(Level);
	for (int Count = 1; Count <= 4; ++Count)
	{
		Shared(Tests + "/guiones_vistas/paris_compartido.txt", Tests + "/guiones_vistas/paris_atajo_compartido.txt", Count, 4);
		for (const char* Level : {"cielo1", "cielo2", "cielo3", "relojero", "cueva", "puerto", "japon", "china", "abuela"}) Mixed(Tests + "/guiones/" + Level + ".txt", Count);
	}
	for (int Count = 2; Count <= 4; ++Count) Games(Count, 60);
	std::printf("%s\n", Failed ? "HAY FALLOS" : "TODO BIEN");
	return Failed ? 1 : 0;
}