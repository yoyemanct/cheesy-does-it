// Corre guiones (ver RCCore/RCScript.h) fuera del motor. Uso: simular <carpeta de niveles .txt> <carpeta de salida> guion...
#include "RCCore/RCScript.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
using namespace rc;

static World LoadWorld(const std::string& File)
{
	World W; std::ifstream In(File); std::string Line, K;
	if (!In) { std::cerr << "falta " << File << "\n"; std::exit(2); }
	while (std::getline(In, Line))
	{
		std::istringstream S(Line); if (!(S >> K)) continue; Collider C; Mover M;
		if (K == "floor") S >> W.Floor >> W.Drop;
		else if (K == "start") S >> W.Start.X >> W.Start.Y >> W.Start.Z >> W.Start.Yaw;
		else if (K == "goal") { W.Finish.bValid = true; S >> W.Finish.X >> W.Finish.Y >> W.Finish.Z >> W.Finish.R; }
		else if (K == "box") { S >> C.X0 >> C.X1 >> C.Z0 >> C.Z1 >> C.Y0 >> C.Y1 >> C.Bot >> C.bLost >> C.Mover; W.Cols.push_back(C); }
		else if (K == "cyl") { C.Shape = EShape::Cylinder; S >> C.CX >> C.CZ >> C.R >> C.Y0 >> C.Y1 >> C.Bot >> C.bLost >> C.Mover; W.Cols.push_back(C); }
		else if (K == "sph") { C.Shape = EShape::Sphere; S >> C.CX >> C.CY >> C.CZ >> C.R >> C.Mover; W.Cols.push_back(C); }
		else if (K == "slide") { S >> M.Axis >> M.Amp >> M.W; W.Movers.push_back(M); }
		else if (K == "pend") { M.Kind = EMover::Pendulum; S >> M.X >> M.Y >> M.Z >> M.L >> M.Amp >> M.W >> M.Ph; W.Movers.push_back(M); }
		else if (K == "pulley") { M.Kind = EMover::Pulley; S >> M.Range >> M.VMax >> M.Acc >> M.Wait >> M.bSack; W.Movers.push_back(M); }
		else if (K == "mate") { M.Kind = EMover::PulleyMate; W.Movers.push_back(M); }
		else if (K == "balloon") { M.Kind = EMover::Balloon; S >> M.Range >> M.VMax >> M.Acc >> M.Wait; W.Movers.push_back(M); }
		else if (K == "check") { Respawn R; S >> R.X >> R.Y >> R.Z >> R.Yaw >> R.R; W.Checks.push_back(R); }
		else if (K == "bit") { Bit B; S >> B.X >> B.Y >> B.Z; W.Bits.push_back(B); }
		if (!S) { std::cerr << "linea mala: " << Line << "\n"; std::exit(2); }
	}
	return W;
}

int main(int Argc, char** Argv)
{
	int Bad = 0;
	for (int I = 3; I < Argc; ++I)
	{
		std::ifstream In(Argv[I], std::ios::binary);
		const std::string Text((std::istreambuf_iterator<char>(In)), std::istreambuf_iterator<char>());
		Script Run; std::string Error, Name = Argv[I];
		Name = Name.substr(Name.find_last_of("/\\") + 1); Name = Name.substr(0, Name.find_last_of('.'));
		if (!Run.Load(Text, Error)) { std::cout << Name << ": ERROR " << Error << "\n"; ++Bad; continue; }
		World W = LoadWorld(std::string(Argv[1]) + "/" + Run.Level + ".txt");
		Sim S(W, Run.Wheel, Run.bEasy); S.T = Run.Phase; if (Run.bSpawn) S.Spawn(Run.SpawnAt);
		std::ofstream Out(std::string(Argv[2]) + "/" + Name + ".csv", std::ios::binary); Out << Script::Header();
		long Step = 0;
		for (; !Run.Finished(S); ++Step) { S.Events.clear(); const Input Keys = Run.Next(S, FixedDt); S.Step(FixedDt, Keys); Out << Script::Row(S, Step, Step, 0, Keys); }
		std::printf("%-18s t=%6.2f meta=%d caidas=%d control=%d pos=(%.2f %.2f %.2f) linea_piloto=%d\n", Name.c_str(), Step * FixedDt, S.bDone, S.Falls, S.CheckIndex, S.X, S.Y, S.Z, Run.PilotLine());
	}
	return Bad;
}