// Taller del relojero: compara RCVals (C++) con lo que saca ver_taller.cjs del prototipo y escribe las poses para su vista.
// Uso: taller <movimientos.txt> <salida.txt>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

#include "RCCore/RCVals.h"
using namespace rc;

int main(int, char** Args)
{
	std::ifstream In(Args[1]);
	std::ofstream Out(Args[2]);
	const double Beat = 180.0 / 168.0;
	std::vector<Piece> Pieces;
	std::vector<Vec3> Route;
	Place Stage;
	double A = 0, B = 0, Lap = 0, Worst[4] = {};
	int Couples = 0, Count[4] = {};
	const auto Note = [&](int K, double Mine, double Theirs) { Worst[K] = std::max(Worst[K], std::fabs(Mine - Theirs)); ++Count[K]; };
	std::string Kind;
	while (In >> Kind)
	{
		if (Kind == "pieza")
		{
			std::string Move;
			Piece P;
			Vec3 R;
			double S;
			In >> Move >> P.Base.Pos.X >> P.Base.Pos.Y >> P.Base.Pos.Z >> R.X >> R.Y >> R.Z >> S >> P.A >> P.W >> P.Phase;
			P.Kind = Move == "vaiven" ? EPiece::Swing : Move == "escape" ? EPiece::Escape : Move == "campana" ? EPiece::Bell : EPiece::Turn;
			P.Base.Rot = FromEuler(R);
			P.Base.Scale = {S, S, S};
			Pieces.push_back(P);
		}
		else if (Kind == "parejas") In >> Stage.X >> Stage.Y >> Stage.Z >> Stage.S >> A >> B >> Couples >> Lap;
		else if (Kind == "ruta") { Vec3 P; In >> P.X >> P.Z; Route.push_back(P); }
		else if (Kind == "aguja")
		{
			double X, Forward, Travel, Minute, Hour;
			In >> X >> Forward >> Travel >> Minute >> Hour;
			const double Mine = RouteProgress(Route, X, Forward);
			Note(2, Mine, Travel);
			const double At = std::max(0.0, std::min(0.985, Mine) - 1e-9); // el prototipo se acerca a este valor desde abajo
			Note(3, MinuteHand(At), Minute);
			Note(3, HourHand(At), Hour);
		}
		else
		{
			double T;
			int I, Done;
			In >> T >> I >> Done;
			const bool bPiece = Kind == "giro";
			const Pose P = bPiece ? PieceAt(Pieces[static_cast<size_t>(I)], T, Done != 0) : Dancer(I, Couples, Stage, A, B, Lap, T, Beat);
			const Vec3 V[] = {Rotate(P.Rot, {P.Scale.X, 0, 0}), Rotate(P.Rot, {0, P.Scale.Y, 0}), Rotate(P.Rot, {0, 0, P.Scale.Z}), P.Pos};
			Out << Kind << ' ' << T << ' ' << I << ' ' << Done;
			for (const Vec3& Q : V) for (const double Mine : {Q.X, Q.Y, Q.Z}) { double Theirs; In >> Theirs; Note(bPiece ? 0 : 1, Mine, Theirs); Out << ' ' << Mine; }
			Out << '\n';
		}
	}
	const char* Names[] = {"piezas", "parejas", "avance", "agujas"};
	int Bad = 0;
	// los datos del nivel van con cinco decimales
	for (int I = 0; I < 4; ++I) { std::printf("%-8s %6d comprobaciones, error máx %.3g\n", Names[I], Count[I], Worst[I]); Bad += !Count[I] || Worst[I] > 2e-4; }
	return Bad;
}
