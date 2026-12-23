// Saca de una partida grabada los puntos de paso para la carrera. Uso: ruta <nivel.txt> <guion> <salida> <ritmo en m/s>
#include <cmath>
#include <cstdio>
#include <iterator>
#include "RCCore/RCScript.h"
#include "mundo.h"

int main(int, char** Argv)
{
	World W = LoadWorld(Argv[1]);
	std::ifstream File(Argv[2]);
	const std::string Text((std::istreambuf_iterator<char>(File)), {});
	Script Run;
	std::string Error;
	if (!Run.Load(Text, Error)) { std::printf("%s\n", Error.c_str()); return 2; }
	Sim S(W, Run.Wheel, Run.bEasy);
	S.T = Run.Phase;
	S.CP = W.Start;
	S.Spawn(W.Start);
	S.MoveWorld(0);
	std::FILE* Out = std::fopen(Argv[3], "w");
	std::fprintf(Out, "# Puntos de paso de %s, sacados de su guion: punto x z [pieza movil que lo lleva]\nritmo %s\n", Run.Level.c_str(), Argv[4]);
	double LX = 1e9, LZ = 1e9, PX = 0, PZ = 0;
	int LM = -1, PM = -1, Count = 0;
	bool bWas = false;
	const auto Add = [&](double X, double Z, int M)
	{
		if (M == LM && Hypot(X - LX, Z - LZ) < 0.25) return;
		if (M >= 0) std::fprintf(Out, "punto %.2f %.2f %d\n", X, Z, M);
		else std::fprintf(Out, "punto %.2f %.2f\n", X, Z);
		LX = X; LZ = Z; LM = M; ++Count;
	};
	while (!Run.Finished(S))
	{
		S.Step(FixedDt, Run.Next(S, FixedDt));
		if (S.bGround && S.State == EState::Play)
		{
			const int M = S.On >= 0 ? W.Cols[static_cast<size_t>(S.On)].Mover : -1;
			// se aparta del borde hacia los lados: cada corredor va además corrido por su calle
			double SX = S.X, SZ = S.Z;
			if (S.On >= 0)
			{
				const Collider& C = W.Cols[static_cast<size_t>(S.On)];
				const bool bNorth = std::fabs(S.VZ) >= std::fabs(S.VX);
				double A, B, &V = bNorth ? SX : SZ;
				if (C.Shape == EShape::Box) { A = bNorth ? C.X0 : C.Z0; B = bNorth ? C.X1 : C.Z1; }
				else
				{
					const double D = bNorth ? S.Z - C.CZ : S.X - C.CX, H = std::sqrt(std::max(0.0, C.R * C.R - D * D)), O = bNorth ? C.CX : C.CZ;
					A = O - H; B = O + H;
				}
				const double Inset = std::min(1.2, (B - A) / 2);
				V = Clamp(V, A + Inset, B - Inset);
			}
			const double X = SX - (M >= 0 ? W.Movers[static_cast<size_t>(M)].OX : 0), Z = SZ - (M >= 0 ? W.Movers[static_cast<size_t>(M)].OZ : 0);
			if (!bWas || (M != PM && Count)) { if (bWas) Add(PX, PZ, PM); Add(X, Z, M); }
			else if (Hypot(X - LX, Z - LZ) > 1.6) Add(X, Z, M);
			PX = X; PZ = Z; PM = M;
			bWas = true;
		}
		else if (bWas) { Add(PX, PZ, PM); bWas = false; }
	}
	if (W.Finish.bValid) Add(W.Finish.X, W.Finish.Z, -1);
	std::fclose(Out);
	std::printf("%s: %d puntos, meta %d, %.1f s, caidas %d\n", Run.Level.c_str(), Count, S.bDone, S.Time, S.Falls);
	return S.bDone ? 0 : 1;
}
