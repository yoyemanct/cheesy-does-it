// China, el dragón de papel: compara RCVals (C++) con lo que saca ver_china.cjs del prototipo y escribe las poses para su vista.
// Uso: china <movimientos.txt> <salida.txt>
// Cada línea: pieza, instante, número, sus datos y las 12 cifras de su matriz en el prototipo
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>

#include "RCCore/RCVals.h"
using namespace rc;

int main(int, char** Args)
{
	std::ifstream In(Args[1]);
	std::ofstream Out(Args[2]);
	const double Beat = 180.0 / 168.0;
	const auto Point = [&In] { Vec3 P; In >> P.X >> P.Y >> P.Z; return P; };
	std::map<std::string, std::pair<int, double>> Seen;
	std::string Kind;
	while (In >> Kind)
	{
		double T;
		int I;
		In >> T >> I;
		const size_t N = static_cast<size_t>(I);
		Pose P;
		const auto Body = [&In] { Dragon D; In >> D.X >> D.Y >> D.From >> D.Rise >> D.Long >> D.Wide >> D.Side >> D.High >> D.Wave >> D.Cycle >> D.Calm; return D; };
		if (Kind == "aleta" || Kind == "luz") { const Dragon D = Body(); int Count; In >> Count; P = DragonFins(D, I / 4, Count, T, Beat)[N % 4]; }
		else if (Kind == "lomo") { const Dragon D = Body(); double Step; In >> Step; P.Pos = DragonSpine(D, (I + 0.5) * Step, T, Beat); }
		else if (Kind == "cabeza") P = DragonHead(Point(), T, Beat)[N];
		else if (Kind == "perla") P = DragonPearl(Point(), T, Beat);
		else if (Kind == "globo") { SkyLamp Item; Item.At = Point(); In >> Item.Size >> Item.Turn; P = SkyLampAt(Item, T, Beat); }
		else { std::printf("pieza desconocida: %s\n", Kind.c_str()); return 1; }
		const Vec3 V[] = {Rotate(P.Rot, {P.Scale.X, 0, 0}), Rotate(P.Rot, {0, P.Scale.Y, 0}), Rotate(P.Rot, {0, 0, P.Scale.Z}), P.Pos};
		Out << Kind << ' ' << T << ' ' << I;
		auto& S = Seen[Kind];
		for (const Vec3& Q : V) for (const double Mine : {Q.X, Q.Y, Q.Z})
		{
			double Theirs;
			In >> Theirs;
			++S.first;
			S.second = std::max(S.second, std::fabs(Mine - Theirs));
			Out << ' ' << Mine;
		}
		Out << '\n';
	}
	bool bGood = !Seen.empty();
	for (const auto& [Name, S] : Seen)
	{
		std::printf("%-9s %6d comprobaciones, diferencia máxima %.1e\n", Name.c_str(), S.first, S.second);
		bGood &= S.second < 1e-3;
	}
	// sonido al pisar: tambor en cada aterrizaje; papel al subir y luego cada 3 compases, aunque se salte en medio
	StepCue Drum{0, 2}, Paper{3, 58, 3};
	int Drums = 0, Papers = 0;
	for (int I = 0; I < 1200; ++I) // 20 s: farol, salto, el mismo farol, salto, lomo con un brinco cada segundo
	{
		const double Now = I / 60.0;
		const int Mover = Now < 1 ? 1 : Now < 2 ? -1 : Now < 3 ? 1 : Now < 4 ? -1 : I % 60 < 6 ? -1 : 3 + I % 50;
		Drums += Stepped(Drum, Mover, Now, Beat);
		Papers += Stepped(Paper, Mover, Now, Beat);
	}
	const bool bAgain = Stepped(Paper, 10, 0.5, Beat); // se empezó de nuevo: el reloj vuelve atrás
	std::printf("sonidos al pisar: tambor %d de 2, papel %d de 5, de nuevo %d de 1\n", Drums, Papers, bAgain);
	bGood &= Drums == 2 && Papers == 5 && bAgain;
	std::puts(bGood ? "BIEN" : "MAL");
	return bGood ? 0 : 1;
}
