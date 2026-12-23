// Compara RCVals (C++) con las matrices que saca ver_cielo.cjs del prototipo. Entrada: poses.txt, que escribe vals.cjs.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "RCCore/RCSim.h"
#include "RCCore/RCVals.h"
using namespace rc;

static double Off(const Pose& P, const double* M)
{
	const Vec3 X = Rotate(P.Rot, {P.Scale.X, 0, 0}), Y = Rotate(P.Rot, {0, P.Scale.Y, 0}), Z = Rotate(P.Rot, {0, 0, P.Scale.Z});
	const double Mine[] = {X.X, X.Y, X.Z, Y.X, Y.Y, Y.Z, Z.X, Z.Y, Z.Z, P.Pos.X, P.Pos.Y, P.Pos.Z};
	double E = 0;
	for (int I = 0; I < 12; ++I) E = std::max(E, std::fabs(Mine[I] - M[I]));
	return E;
}

int main(int, char** Args)
{
	std::ifstream In(Args[1]);
	const double Beat = 180.0 / 168.0;
	double Worst[6] = {};
	int Count[6] = {};
	std::string Kind;
	const auto Note = [&](int K, double E) { Worst[K] = std::max(Worst[K], E); ++Count[K]; };
	while (In >> Kind)
	{
		double T;
		In >> T;
		if (Kind == "gig" || Kind == "met")
		{
			Place W;
			In >> W.X >> W.Y >> W.Z >> W.S >> W.Yaw;
			for (const Pose& P : Kind == "gig" ? Accordion(W, T, Beat) : Metronome(W, T, Beat))
			{
				double M[12];
				for (double& V : M) In >> V;
				Note(Kind == "gig" ? 0 : 1, Off(P, M));
			}
		}
		else if (Kind == "pulso") { double V; In >> V; Note(2, std::fabs(V - Pulse(T, Beat))); }
		else if (Kind == "sombrilla")
		{
			Mover M;
			M.Beat = Beat;
			double V[12];
			In >> M.Ph;
			for (double& Q : V) In >> Q;
			Pose P = Umbrella(Sunk(M, T));
			P.Pos.X += V[9];
			P.Pos.Y += 4.4;
			P.Pos.Z += V[11];
			Note(3, Off(P, V));
		}
		else if (Kind == "nota")
		{
			// a los lados y en altura cada nota lleva un azar propio: se comparan avance, giro y tamaño
			int I;
			double V[12];
			In >> I;
			for (double& Q : V) In >> Q;
			Pose P = rc::Note(I, T, Beat);
			P.Pos.X = V[9];
			P.Pos.Y = V[10];
			Note(5, Off(P, V));
		}
		else if (Kind == "tela") { double X, Y, Z, S, A, B; In >> X >> Y >> Z >> S >> A >> B; const Pose P = Cloth(X, Y, A, B); Note(4, std::max(std::fabs(P.Pos.Z - Z), std::fabs(P.Scale.Z - S))); }
	}
	const char* Names[] = {"acordeones", "metrónomos", "pulso", "sombrillas", "telas", "notas"};
	int Bad = 0;
	for (int I = 0; I < 6; ++I) { std::printf("%-11s %5d comprobaciones, error máx %.3g\n", Names[I], Count[I], Worst[I]); Bad += !Count[I] || Worst[I] > 1e-6; }
	return Bad;
}
