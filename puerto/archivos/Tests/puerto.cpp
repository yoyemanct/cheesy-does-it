// Puerto de los cerros: compara RCVals (C++) con lo que saca ver_puerto.cjs del prototipo y escribe las poses para su vista.
// Uso: puerto <movimientos.txt> <salida.txt>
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
	std::vector<Place> Boats;
	std::vector<Gull> Gulls;
	std::vector<Awning> Awnings;
	std::vector<Mover> Movers;
	std::vector<Vec3> Wheels;
	std::vector<double> Sides;
	Vec3 From, Along, Lamp;
	double FarYaw = 0;
	Place Cat;
	std::map<std::string, std::pair<int, double>> Seen;
	std::string Kind;
	while (In >> Kind)
	{
		if (Kind == "+barco") { Place P; In >> P.X >> P.Y >> P.Z >> P.Yaw >> P.S; Boats.push_back(P); }
		else if (Kind == "+gaviota") { Gull G; In >> G.X >> G.Y >> G.Z >> G.R >> G.W >> G.Phase >> G.S; Gulls.push_back(G); }
		else if (Kind == "+toldo")
		{
			Awning A;
			double Side, Width;
			In >> A.Wall.Pos.X >> A.Wall.Pos.Y >> A.Wall.Pos.Z >> Side >> A.Long >> A.Slide >> Width;
			A.Wall.Rot = FromEuler({0, Side > 0 ? 0 : 3.14159265358979323846, 0});
			A.Half = Width / 2 - 0.3;
			Awnings.push_back(A);
		}
		else if (Kind == "+mover") { Mover M; M.Kind = EMover::Glide; M.Beat = Beat; In >> M.Cycle >> M.Ph >> M.Start >> M.Open >> M.Hold >> M.Shut; Movers.push_back(M); }
		else if (Kind == "+rueda") { Vec3 P; double Side; In >> P.X >> P.Y >> P.Z >> Side; Wheels.push_back(P); Sides.push_back(Side); }
		else if (Kind == "+lejos") In >> From.X >> From.Y >> From.Z >> Along.X >> Along.Y >> Along.Z >> FarYaw;
		else if (Kind == "+gato") In >> Cat.X >> Cat.Y >> Cat.Z >> Cat.Yaw >> Cat.S;
		else if (Kind == "+faro") In >> Lamp.X >> Lamp.Y >> Lamp.Z;
		else if (Kind == "destello")
		{
			double T, Yaw, Size;
			Vec3 Eye;
			In >> T >> Eye.X >> Eye.Y >> Eye.Z >> Yaw >> Size;
			const double Mine = LampFlash(BeamYaw(T, Beat), Lamp, Eye);
			auto& S = Seen[Kind];
			S.first += 2;
			S.second = std::max({S.second, std::fabs(BeamYaw(T, Beat) - Yaw), std::fabs(Mine - Size)});
		}
		else
		{
			double T;
			int I;
			In >> T >> I;
			const size_t N = static_cast<size_t>(I);
			bool bCloth = true;
			Pose P;
			if (Kind == "barco") P = Boat(Boats[N], T);
			else if (Kind == "gaviota") P = GullAt(Gulls[N / 3], T)[N % 3];
			else if (Kind == "toldo") P = AwningAt(Awnings[N / 4], Glided(Movers[N / 4], T), bCloth)[N % 4];
			else if (Kind == "rueda") { double Travel; In >> Travel; P = CableWheel(Wheels[N], Sides[N], Travel); }
			else if (Kind == "gato") P = Breath(Cat, T);
			else if (Kind == "lejos") P = FarCar(I, From, Along, FarYaw, T);
			const Vec3 V[] = {Rotate(P.Rot, {P.Scale.X, 0, 0}), Rotate(P.Rot, {0, P.Scale.Y, 0}), Rotate(P.Rot, {0, 0, P.Scale.Z}), P.Pos};
			Out << Kind << ' ' << T << ' ' << I << ' ' << (bCloth || N % 4);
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
