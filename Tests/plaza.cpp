// Plaza Mayor: compara RCVals (C++) con lo que saca ver_plaza.cjs del prototipo y escribe las poses para su vista.
// Uso: plaza <poses.txt> <salida.txt>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "RCCore/RCVals.h"
using namespace rc;

static void Matrix(const Pose& P, double* M)
{
	const Vec3 V[] = {Rotate(P.Rot, {P.Scale.X, 0, 0}), Rotate(P.Rot, {0, P.Scale.Y, 0}), Rotate(P.Rot, {0, 0, P.Scale.Z}), P.Pos};
	for (int I = 0; I < 4; ++I) { M[I * 3] = V[I].X; M[I * 3 + 1] = V[I].Y; M[I * 3 + 2] = V[I].Z; }
}

int main(int, char** Args)
{
	std::ifstream In(Args[1]);
	std::ofstream Out(Args[2]);
	const double Beat = 180.0 / 168.0;
	double Worst[4] = {};
	int Count[4] = {};
	std::string Kind;
	Vec3 Guitar, Box;
	In >> Guitar.X >> Guitar.Y >> Guitar.Z >> Box.X >> Box.Y >> Box.Z;
	const auto Note = [&](int K, double Mine, double Theirs) { Worst[K] = std::max(Worst[K], std::fabs(Mine - Theirs)); ++Count[K]; };
	while (In >> Kind)
	{
		double T, Q;
		int I;
		In >> T >> I;
		if (Kind == "cuerda") { double Since; In >> Since >> Q; Note(0, StringOffset(I, T, StringSwing(I, T, Beat, Strum(Since))), Q); }
		else if (Kind == "bombilla") { In >> Q; Note(1, BulbGroup(I, T, Beat), Q); }
		else
		{
			const Pose P = Kind == "nota" ? PlazaNote(I, Guitar, T, Beat) : Carousel(Box, T, Beat)[static_cast<size_t>(I)];
			double M[12];
			Matrix(P, M);
			Out << Kind << ' ' << T << ' ' << I;
			for (const double V : M) { In >> Q; Note(Kind == "nota" ? 2 : 3, V, Q); Out << ' ' << V; }
			Out << '\n';
		}
	}
	const char* Names[] = {"cuerdas", "bombillas", "notas", "caballito"};
	int Bad = 0;
	for (int I = 0; I < 4; ++I) { std::printf("%-10s %5d comprobaciones, error máx %.3g\n", Names[I], Count[I], Worst[I]); Bad += !Count[I] || Worst[I] > 1e-5; }
	return Bad;
}
