// Cocina de la abuela: compara RCVals y RCSim (C++) con lo que saca ver_abuela.cjs del prototipo y escribe las poses para su vista.
// Uso: abuela <movimientos.txt> <salida.txt>
// aguja: instante, 0, sitio y las 12 cifras de su matriz. borde: instante, móvil, 1 si es tecla, ciclo, fase, inicio, sube, arriba, baja y 1 si avisa
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "RCCore/RCSim.h"
#include "RCCore/RCVals.h"
using namespace rc;

int main(int, char** Args)
{
	std::ifstream In(Args[1]);
	std::ofstream Out(Args[2]);
	const double Beat = 180.0 / 168.0;
	int Needles = 0, Edges = 0, Wrong = 0, Lit = 0;
	double Worst = 0;
	std::string Kind;
	while (In >> Kind)
	{
		double T;
		int I;
		In >> T >> I;
		Out << Kind << ' ' << T << ' ' << I;
		if (Kind == "aguja")
		{
			Vec3 At;
			In >> At.X >> At.Y >> At.Z;
			const Pose P = RadioNeedle(At, T, Beat);
			const Vec3 V[] = {Rotate(P.Rot, {P.Scale.X, 0, 0}), Rotate(P.Rot, {0, P.Scale.Y, 0}), Rotate(P.Rot, {0, 0, P.Scale.Z}), P.Pos};
			for (const Vec3& Q : V) for (const double Mine : {Q.X, Q.Y, Q.Z})
			{
				double Theirs;
				In >> Theirs;
				++Needles;
				Worst = std::max(Worst, std::fabs(Mine - Theirs));
				Out << ' ' << Mine;
			}
		}
		else if (Kind == "borde")
		{
			Mover M;
			bool bKey, bTheirs;
			M.Kind = EMover::Glide;
			M.Beat = Beat;
			In >> bKey >> M.Cycle >> M.Ph >> M.Start >> M.Open >> M.Hold >> M.Shut >> bTheirs;
			const bool bMine = EdgeWarns(M, T, bKey);
			++Edges;
			Lit += bMine;
			Wrong += bMine != bTheirs;
			Out << ' ' << bKey << ' ' << bMine;
		}
		else { std::printf("pieza desconocida: %s\n", Kind.c_str()); return 1; }
		Out << '\n';
	}
	std::printf("aguja: %d comprobaciones, diferencia máxima %.1e\navisos: %d instantes, %d encendidos, %d distintos\n", Needles, Worst, Edges, Lit, Wrong);
	const bool bGood = Needles > 0 && Edges > 0 && Worst < 1e-3 && !Wrong;
	std::puts(bGood ? "BIEN" : "MAL");
	return bGood ? 0 : 1;
}
