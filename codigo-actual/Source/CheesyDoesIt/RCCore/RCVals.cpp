#include "RCCore/RCVals.h"

#include <algorithm>
#include <cmath>

namespace rc
{
	constexpr double ValsPi = 3.14159265358979323846;

	static double Frac(double X) { return X - std::floor(X); }

	double Pulse(double Time, double Beat)
	{
		const double B = Frac(Time / Beat);
		return std::exp(-B * 5) + 0.45 * std::exp(-Frac(B + 2.0 / 3) * 7) + 0.45 * std::exp(-Frac(B + 1.0 / 3) * 7);
	}

	Pose Umbrella(double Sunk)
	{
		Pose Out;
		Out.Pos.Y = -0.55 * Sunk;
		Out.Scale = {1 - 0.86 * Sunk, 1 + 2.2 * Sunk, 1 - 0.86 * Sunk};
		return Out;
	}

	Pose Note(int Index, double Time, double Beat)
	{
		// dispersión fija de cada nota, a los lados y en altura
		static const double Side[NoteCount] = {0.62, -0.35, 0.08, -0.81, 0.93, -0.12, 0.44, -0.58, 0.27, -0.97, 0.71, -0.24, 0.52, -0.69};
		static const double Lift[NoteCount] = {-0.4, 0.75, 0.1, -0.85, 0.33, 0.96, -0.17, -0.62, 0.58, 0.21, -0.94, 0.81, -0.29, 0.47};
		const double L = Frac(Time / Beat / 8 + static_cast<double>(Index) / NoteCount), E = 1 - (1 - L) * (1 - L);
		Pose Out;
		Out.Pos.X = 23.5 + E * 9 + Side[Index] * 7 * L + std::sin(Time * 1.3 + Index) * 0.7;
		Out.Pos.Y = 15 + std::sin(L * ValsPi) * 6 + Lift[Index] * 3 * L + std::fabs(std::sin(Time / Beat * ValsPi * 1.5 + Index)) * 0.7;
		Out.Pos.Z = -221 + E * 62;
		Out.Rot = FromEuler({0, 0, std::sin(Time * 2 + Index) * 0.35});
		const double S = 1.1 * std::min({1.0, L * 7, (1 - L) * 5});
		Out.Scale = {S, S, S};
		return Out;
	}

	Pose At(const Place& Where)
	{
		Pose Out;
		Out.Pos = {Where.X, Where.Y, Where.Z};
		Out.Rot = FromEuler({0, Where.Yaw, 0});
		Out.Scale = {Where.S, Where.S, Where.S};
		return Out;
	}

	Pose Attach(const Pose& Parent, const Vec3& Pos, const Vec3& Euler, const Vec3& Scale)
	{
		const double S = Parent.Scale.X;
		const Vec3 P = Rotate(Parent.Rot, {Pos.X * S, Pos.Y * S, Pos.Z * S});
		Pose Out;
		Out.Pos = {Parent.Pos.X + P.X, Parent.Pos.Y + P.Y, Parent.Pos.Z + P.Z};
		Out.Rot = Mul(Parent.Rot, FromEuler(Euler));
		Out.Scale = {Scale.X * S, Scale.Y * S, Scale.Z * S};
		return Out;
	}

	std::vector<Pose> Accordion(const Place& Where, double Time, double Beat)
	{
		Pose Root = At(Where);
		Root.Pos.Y += std::sin(Time * 0.5 + Where.X) * 0.5;
		// abierto de 0 a 1: el fuelle se alarga y se curva en abanico
		const double Open = 0.5 + 0.5 * std::sin(Time / Beat * ValsPi / 2);
		const double Length = 3.2 + 2.6 * Open, Bend = 0.16 + 0.2 * Open, R = Length / (2 * Bend);
		const auto OnArc = [&](double U) { return Attach(Root, {std::sin(U * Bend) * R, (std::cos(U * Bend) - 1) * R, 0}, {0, 0, -U * Bend}); };
		std::vector<Pose> Out{OnArc(-1), OnArc(1)};
		for (int I = 0; I < AccordionRibs; ++I) Out.push_back(OnArc((I + 0.5) / AccordionRibs * 2 - 1));
		return Out;
	}

	std::vector<Pose> Metronome(const Place& Where, double Time, double Beat)
	{
		Pose Root = At(Where);
		Root.Pos.Y += std::sin(Time * 0.4 + Where.X) * 0.35;
		const Pose Axle = Attach(Root, {0, -2.2, 1.95}, {-0.1, 0, 0});
		return {Root, Attach(Axle, {}, {0, 0, 0.5 * std::sin(Time / Beat * ValsPi)})};
	}

	Pose Cloth(double X, double Y, double Back, double Front)
	{
		const double A = Back + 0.1, B = Front - 0.1;
		Pose Out;
		Out.Pos = {X, Y, A};
		Out.Scale.Z = std::max(0.05, A - B);
		return Out;
	}
}
