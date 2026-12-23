// Corre guiones (ver RCCore/RCScript.h) fuera del motor. Uso: simular <carpeta de niveles .txt> <carpeta de salida> guion...
#include "RCCore/RCScript.h"
#include "mundo.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
using namespace rc;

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