// Jardín de Japón: compara RCVals (C++) con lo que saca ver_japon.cjs del prototipo y escribe las poses para su vista.
// Uso: japon <movimientos.txt> <salida.txt>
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
		if (Kind == "cana")
		{
			Reed Item;
			double Open;
			Item.At = Point();
			In >> Item.Side >> Item.Lift;
			Item.Spout = Point();
			In >> Open;
			P = ReedAt(Item, Open)[N % 2];
		}
		else if (Kind == "cola") { const Vec3 At = Point(); double Phase; In >> Phase; P = FishTail(At, Phase, T, Beat); }
		else if (Kind == "banderin") { const Vec3 At = Point(); double Side, Phase; int Row; In >> Side >> Phase >> Row; P = Pennant(At, Side, Phase, Row, T); }
		else if (Kind == "saluda") P = CatWave(Point(), T, Beat);
		else if (Kind == "brazo") { CatArm Arm; Arm.Shoulder = Point(); Arm.Elbow = Point(); Arm.Hand = Point(); double Rise; In >> Rise; P = CatArmAt(Arm, Rise)[N]; }
		else if (Kind == "petalo") { const Vec3 Eye = Point(); Petal Item; In >> Item.X >> Item.Y >> Item.Z >> Item.Speed >> Item.Turn; P = PetalAt(Item, Eye, T, Beat); }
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
		bGood &= S.second < 2e-2;
	}
	std::puts(bGood ? "BIEN" : "MAL");
	return bGood ? 0 : 1;
}
