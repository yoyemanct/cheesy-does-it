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

	double Strum(double Since) { return Since < 0 ? 0 : std::exp(-1.6 * Since); }

	double StringSwing(int Index, double Time, double Beat, double Strummed)
	{
		const double Turn = Index / 2 / 3.0;
		return std::max(std::exp(-Frac(Time / Beat - Turn) * 3.2) * 0.075, Strummed * 0.13);
	}

	double StringOffset(int Index, double Time, double Swing) { return Swing * std::sin(Time * (70 + Index * 9)); }

	double BulbGroup(int Group, double Time, double Beat) { return 0.6 + 1.4 * std::exp(-Frac(Time / Beat - Group / 3.0) * 4); }

	Pose PlazaNote(int Index, const Vec3& Guitar, double Time, double Beat)
	{
		const double L = Frac(Time / Beat / 9 + Index / 9.0), S = std::min({1.0, L * 8, (1 - L) * 4});
		Pose Out;
		Out.Pos = {Guitar.X + 0.4 + std::sin(Index * 2.4) * (1 + L * 7) + std::sin(Time + Index) * 0.2, Guitar.Y + 0.3 + L * 4.4, Guitar.Z + 0.06 + std::sin(Index * 1.7) * 0.3};
		Out.Rot = FromEuler({0, 0, std::sin(Time * 2 + Index) * 0.3});
		Out.Scale = {S, S, S};
		return Out;
	}

	std::vector<Pose> Carousel(const Vec3& Box, double Time, double Beat)
	{
		Pose Plate;
		Plate.Pos = Box;
		Plate.Rot = FromEuler({0, Time * 2 * ValsPi / (4 * Beat), 0});
		return {Plate, Attach(Plate, {0, 0.05 + 0.13 * std::fabs(std::sin(Time / Beat * ValsPi)), 0}, {})};
	}

	Pose PieceAt(const Piece& What, double Time, bool bDone)
	{
		double Angle = What.A + What.W * Time;
		if (What.Kind == EPiece::Swing) Angle = What.A * std::sin(What.W * Time + What.Phase);
		if (What.Kind == EPiece::Bell) Angle = bDone ? 0.55 * std::sin(Time * 13) : What.A * std::sin(What.W * Time + What.Phase);
		if (What.Kind == EPiece::Escape)
		{
			const double Q = What.W * Time + What.Phase;
			Angle = std::floor(Q / ValsPi + 0.5) * 2 * ValsPi / 24 + 0.05 * std::sin(Q);
		}
		Pose Out = What.Base;
		Out.Rot = Mul(What.Base.Rot, FromEuler({0, 0, Angle}));
		return Out;
	}

	Pose Dancer(int Index, int Count, const Place& Where, double A, double B, double Lap, double Time, double Beat)
	{
		const double K = Frac(Time / (Lap * Beat) + static_cast<double>(Index) / Count), Turn = ValsPi * (1 - K);
		const double S = Where.S * std::max(0.001, std::min({1.0, K * 14, (1 - K) * 14}));
		Pose Out;
		Out.Pos = {Where.X + std::cos(Turn) * A, Where.Y + 0.1 + 0.28 * std::fabs(std::sin(Time / Beat * ValsPi * 1.5)), Where.Z + std::sin(Turn) * B};
		Out.Rot = FromEuler({0, -Time * ValsPi / Beat, 0});
		Out.Scale = {S, S, S};
		return Out;
	}

	double RouteProgress(const std::vector<Vec3>& Route, double X, double Forward)
	{
		double Total = 0, Best = 1e9, At = 0, Before = 0;
		for (size_t I = 1; I < Route.size(); ++I) Total += std::hypot(Route[I].X - Route[I - 1].X, Route[I].Z - Route[I - 1].Z);
		for (size_t I = 1; I < Route.size(); ++I)
		{
			const double DX = Route[I].X - Route[I - 1].X, DZ = Route[I].Z - Route[I - 1].Z, L = std::hypot(DX, DZ);
			if (L <= 0) continue;
			const double K = std::clamp(((X - Route[I - 1].X) * DX + (Forward - Route[I - 1].Z) * DZ) / (L * L), 0.0, 1.0);
			const double Away = std::hypot(X - Route[I - 1].X - DX * K, Forward - Route[I - 1].Z - DZ * K);
			if (Away < Best - 0.01) { Best = Away; At = (Before + K * L) / Total; }
			Before += L;
		}
		return At;
	}

	// la aguja avanza a saltitos, como un reloj de verdad
	static double Quarter(double Progress) { return (45 + 15 * std::floor(Progress * 180) / 180) / 60; }
	double MinuteHand(double Progress) { return -Quarter(Progress) * 2 * ValsPi; }
	double HourHand(double Progress) { return -(11 + Quarter(Progress)) / 12 * 2 * ValsPi; }

	// ---------- sonidos de cada lugar ----------
	bool Passed(double Before, double Now, double Beat, double Cycle, double Phase, double At)
	{
		const auto Lap = [&](double T) { return std::floor((T / Beat - Phase - At) / Cycle); };
		return Now > Before && Lap(Now) > Lap(Before);
	}

	// ---------- cueva ----------
	Pose Boat(double Time)
	{
		const double A = Time * 0.035;
		Pose Out;
		Out.Pos = {-6 + std::cos(A) * 9, -28.05 + std::sin(Time * 0.8) * 0.06, -66 - std::sin(A) * 34};
		Out.Rot = FromEuler({0, std::atan2(-std::sin(A) * 9, -std::cos(A) * 34) + ValsPi, std::sin(Time * 0.7) * 0.03});
		return Out;
	}

	double CandleLight(const std::vector<Candle>& Candles, const Vec3& At, Vec3& Where)
	{
		constexpr double Reach = 8, Power = 3.85, Away = 2.5;
		Vec3 Sum;
		double Total = 0;
		for (const Candle& C : Candles)
		{
			const double X = C.At.X - At.X, Y = C.At.Y - At.Y, Z = C.At.Z - At.Z, D2 = X * X + Y * Y + Z * Z;
			if (D2 >= Reach * Reach) continue;
			const double Edge = 1 - D2 * D2 / (Reach * Reach * Reach * Reach), D = std::sqrt(std::max(D2, 1e-6));
			const double E = Power * C.I * Edge * Edge / std::max(D2, 0.5);
			Total += E;
			Sum.X += X / D * E;
			Sum.Y += Y / D * E;
			Sum.Z += Z / D * E;
		}
		// con velas a los dos lados se anulan entre sí: entonces alumbra desde arriba
		Sum.Y += Total * 0.35 + 1e-6;
		const double L = std::sqrt(Sum.X * Sum.X + Sum.Y * Sum.Y + Sum.Z * Sum.Z);
		Where = {At.X + Sum.X / L * Away, At.Y + Sum.Y / L * Away, At.Z + Sum.Z / L * Away};
		return Total * Away * Away;
	}

	// ---------- puerto de los cerros ----------
	std::vector<Pose> AwningAt(const Awning& Item, double Open, bool& bCloth)
	{
		const double Drop = 1.5;                 // los brazos nacen más abajo en la fachada
		const double Edge = std::max(0.12, Item.Long - Item.Slide * (1 - Open));
		bCloth = Edge > 0.13;
		std::vector<Pose> Out = {Attach(Item.Wall, {}, {}, {Edge / Item.Long, 1, 1}), Attach(Item.Wall, {-Edge, 0, 0}, {})};
		for (const double Side : {-Item.Half, Item.Half})
			Out.push_back(Attach(Item.Wall, {-Edge / 2, -0.85, Side}, {0, 0, -std::atan2(Drop, Edge)}, {std::hypot(Edge, Drop), 1, 1}));
		return Out;
	}

	Pose CableWheel(const Vec3& At, double Side, double Travel)
	{
		Pose Out;
		Out.Pos = At;
		Out.Rot = Mul(FromEuler({0, ValsPi / 2, 0}), FromEuler({0, 0, Side * Travel / 2.3})); // 2,3 m de radio
		return Out;
	}

	Pose Boat(const Place& Where, double Time)
	{
		Pose Out;
		Out.Pos = {Where.X, Where.Y + std::sin(Time * 0.8 + Where.X) * 0.35 * Where.S, Where.Z};
		Out.Rot = FromEuler({0, Where.Yaw, std::sin(Time * 0.7 + Where.Z) * 0.025});
		Out.Scale = {Where.S, Where.S, Where.S};
		return Out;
	}

	Pose FarCar(int Index, const Vec3& From, const Vec3& Along, double Yaw, double Time)
	{
		const double Wave = 0.5 - 0.5 * std::cos(Time * 0.12 + 1), U = 0.06 + (Index ? 1 - Wave : Wave) * 0.86;
		Pose Out;
		Out.Pos = {From.X + Along.X * U, From.Y + Along.Y * U, From.Z + Along.Z * U};
		Out.Rot = FromEuler({0, Yaw, 0});
		return Out;
	}

	Pose Breath(const Place& Cat, double Time)
	{
		const double B = std::sin(Time * 1.5);
		Pose Out = At(Cat);
		Out.Scale = {Cat.S, Cat.S * (1 + B * 0.022), Cat.S * (1 + B * 0.012)};
		return Out;
	}

	std::vector<Pose> GullAt(const Gull& Bird, double Time)
	{
		const double A = Time * Bird.W + Bird.Phase;
		Pose Body;
		Body.Pos = {Bird.X + std::cos(A) * Bird.R, Bird.Y + std::sin(Time * 0.5 + Bird.Phase) * 2, Bird.Z + std::sin(A) * Bird.R};
		Body.Rot = Mul(FromEuler({0, ValsPi - A, 0}), FromEuler({0, 0, 0.35})); // ladeada hacia el centro de su vuelta
		Body.Scale = {Bird.S, Bird.S, Bird.S};
		const double Flap = std::sin(Time * 4 + Bird.Phase * 3) * 0.32 * (0.4 + 0.6 * std::max(0.0, std::sin(Time * 0.7 + Bird.Phase)));
		return {Body, Attach(Body, {}, {0, 0, Flap}), Attach(Body, {}, {0, 0, -Flap})};
	}

	double BeamYaw(double Time, double Beat) { return ValsPi * (Time / Beat / 6 - 0.5); }

	double LampFlash(double Yaw, const Vec3& Lamp, const Vec3& Eye)
	{
		const double Off = std::sin(Yaw - std::atan2(-(Eye.Z - Lamp.Z), Eye.X - Lamp.X));
		return 78 + 230 * std::exp(-Off * Off * 70);
	}

	Pose Puff(const Place& Chimney, int Index, int Count, double Time, double& Alpha)
	{
		const double Chance = Frac(std::sin(Index * 12.9898 + Chimney.X * 78.233 + Chimney.Z * 37.719) * 43758.5453);
		const double L = Frac((Index + Chance * 0.6) / Count + Time * 0.055), S = Chimney.S, Size = S * (1.6 + L * 9);
		const double Born = std::min(1.0, L / 0.06);
		Alpha = Born * Born * (3 - 2 * Born) * (1 - L) * (1 - L);
		Pose Out;
		Out.Pos = {Chimney.X + (L * L * 16 + std::sin(L * 7 + Chance * 6 + Time * 0.4) * L * 2) * S, Chimney.Y + L * 20 * S, Chimney.Z + (L * 3 + (Chance - 0.5) * L * 4) * S};
		Out.Scale = {Size, Size, Size};
		return Out;
	}

	// ---------- jardín de Japón ----------
	std::vector<Pose> ReedAt(const Reed& Item, double Open)
	{
		const double Tilt = std::asin(std::min(1.0, std::max(-1.0, Item.Lift * (Open - 0.5) / 7.2))); // 7,2 m del eje a la bandeja
		const double Low = Item.At.Y - std::sin(Tilt) * 3 + 0.5, High = Item.Spout.Y;
		Pose Pipe, Jet;
		Pipe.Pos = Item.At;
		Pipe.Rot = FromEuler({0, 0, -Item.Side * Tilt});
		Jet.Pos = {Item.Spout.X, (High + Low) / 2, Item.Spout.Z};
		Jet.Scale.Y = std::max(0.1, High - Low);
		return {Pipe, Jet};
	}

	Pose FishTail(const Vec3& At, double Phase, double Time, double Beat)
	{
		Pose Out;
		Out.Pos = At;
		Out.Rot = FromEuler({0, 0.55 * std::sin(Time / Beat * ValsPi + Phase), 0.1 * std::sin(Time * 1.3)});
		return Out;
	}

	Pose Pennant(const Vec3& At, double Side, double Phase, int Row, double Time)
	{
		Pose Out;
		Out.Pos = At;
		Out.Rot = FromEuler({0.12 * std::sin(Time * 2.1 + Row), Side * 0.35 + 0.25 * std::sin(Time * 1.7 + Phase), 0});
		return Out;
	}

	Pose CatWave(const Vec3& At, double Time, double Beat)
	{
		const auto Ease = [](double U) { U = std::min(1.0, std::max(0.0, U)); return U * U * (3 - 2 * U); };
		const double B = Frac(Time / Beat), Up = B < 0.22 ? Ease(B / 0.22) : 1 - Ease((B - 0.22) / 0.7);
		Pose Out;
		Out.Pos = At;
		Out.Rot = FromEuler({0.1 + 0.62 * Up, 0, -0.16});
		return Out;
	}

	std::vector<Pose> CatArmAt(const CatArm& Arm, double Rise)
	{
		Vec3 Elbow = Arm.Elbow, Hand = Arm.Hand;
		Elbow.Y += Rise * 0.45;
		Hand.Y += Rise;
		// tramo de un metro a lo largo de Z, estirado entre dos puntos
		const auto Between = [](const Vec3& A, const Vec3& B)
		{
			const double X = B.X - A.X, Y = B.Y - A.Y, Z = B.Z - A.Z, Flat = std::hypot(X, Z);
			Pose Out;
			Out.Pos = {(A.X + B.X) / 2, (A.Y + B.Y) / 2, (A.Z + B.Z) / 2};
			Out.Rot = Mul(FromEuler({0, std::atan2(X, Z), 0}), FromEuler({-std::atan2(Y, Flat), 0, 0}));
			Out.Scale.Z = std::hypot(Flat, Y);
			return Out;
		};
		Pose Joint;
		Joint.Pos = Elbow;
		return {Between(Arm.Shoulder, Elbow), Between(Elbow, Hand), Joint};
	}

	Pose PetalAt(const Petal& Item, const Vec3& Eye, double Time, double Beat)
	{
		const auto Wrap = [](double V, double Size, double Shift) { return std::fmod(std::fmod(V, Size) + Shift, Size); };
		const double V = Item.Speed, H = Item.Turn;
		Pose Out;
		Out.Pos = {Eye.X + Wrap(Item.X + Time * 0.9 - Eye.X, 44, 66) - 22 + std::sin(Time / Beat * ValsPi + H) * 0.35,
			-5 + Frac(Item.Y - Time * 0.045 * V) * 19, Eye.Z + Wrap(Item.Z - Eye.Z, 38, 76) - 30};
		Out.Rot = FromEuler({Time * V + H, Time * 0.7 * V, H});
		return Out;
	}

	// ---------- cocina de la abuela ----------
	Pose RadioNeedle(const Vec3& At, double Time, double Beat)
	{
		Pose Out;
		Out.Pos = At;
		Out.Rot = FromEuler({0, 0, 0.8 * std::sin(Time / Beat / 4 * ValsPi * 2)});
		return Out;
	}

	// ---------- China, el dragón de papel ----------
	Vec3 DragonSpine(const Dragon& Item, double U, double Time, double Beat)
	{
		const double Q = std::max(0.0, std::min(1.0, std::min(U, Item.Long - U) / Item.Calm)), Calm = Q * Q * (3 - 2 * Q);
		const double Turn = (U / Item.Wave + Time / Beat / Item.Cycle) * ValsPi * 2;
		return {Item.X + Item.Side * Calm * std::sin(Turn), Item.Y + Item.Rise * U / Item.Long + Item.High * Calm * std::sin(Turn + 1.57), -(Item.From + U)};
	}

	double DragonPhase(const Dragon& Item, double Time, double Beat) { return Frac(Time / Beat / Item.Cycle); }

	std::vector<Pose> DragonFins(const Dragon& Item, int Index, int Count, double Time, double Beat)
	{
		const double U = (Index + 0.5) * Item.Long / Count, Flap = -0.25 + 0.125 * std::sin(Time * 3 + U * 0.6);
		const Vec3 Spine = DragonSpine(Item, U, Time, Beat);
		std::vector<Pose> Out(4);
		for (int Side = 0; Side < 2; ++Side)
		{
			const double S = Side ? -1 : 1;
			Out[Side].Pos = {Spine.X + S * (Item.Wide / 2 + 0.1), Spine.Y - 0.5, Spine.Z};
			Out[Side].Rot = FromEuler({0, 0, S * Flap});
			Out[Side + 2].Pos = {Spine.X + S * (Item.Wide / 2 + 0.03), Spine.Y - 0.04, Spine.Z};
			Out[Side + 2].Scale = {0.18, 0.18, 0.18};
		}
		return Out;
	}

	std::vector<Pose> DragonHead(const Vec3& At, double Time, double Beat)
	{
		const double Turn = Time / Beat * ValsPi;
		Pose Head;
		Head.Pos = {At.X, At.Y + 0.35 * std::sin(Turn * 0.5), At.Z};
		Head.Rot = FromEuler({0, 0.3 + 0.16 * std::sin(Turn), 0.09 * std::sin(Turn + 1)});
		Head.Scale = {1.25, 1.25, 1.25};
		const double Curl = 0.25 * std::sin(Time * 2.2);
		return {Head, Attach(Head, {0, -1.2, 0.6}, {0.12 + 0.38 * std::exp(-Frac(Time / Beat) * 3.5), 0, 0}),
			Attach(Head, {-1.9, 0.5, 4.9}, {0, 0, -Curl}), Attach(Head, {1.9, 0.5, 4.9}, {0, 0, Curl})};
	}

	Pose DragonPearl(const Vec3& At, double Time, double Beat)
	{
		Pose Out;
		Out.Pos = {At.X, At.Y + 0.5 * std::sin(Time / Beat * ValsPi), At.Z};
		Out.Rot = FromEuler({0, 0.5 * std::sin(Time * 0.9), Time * 0.8});
		return Out;
	}

	Pose SkyLampAt(const SkyLamp& Item, double Time, double Beat)
	{
		Pose Out;
		Out.Pos = {Item.At.X + std::sin(Time * 0.3 + Item.Turn) * 0.3, Item.At.Y + 0.3 * std::sin(Time / Beat * ValsPi * 0.5 + Item.Turn), Item.At.Z};
		Out.Rot = FromEuler({0, 0, 0.12 * std::sin(Time + Item.Turn)});
		Out.Scale = {Item.Size, Item.Size, Item.Size};
		return Out;
	}

	bool Sinking(double Phase, double Cycle, double Time, double Beat)
	{
		const auto High = [&](double T) { return std::sin((T / Beat + Phase) * ValsPi * 2 / Cycle); };
		return High(Time + 0.2) < High(Time);
	}

	bool Stepped(StepCue& Cue, int Mover, double Time, double Beat)
	{
		const bool bBefore = Cue.bOn, bLoop = Cue.Every > 0;
		Cue.bOn = Mover >= Cue.First && Mover <= Cue.Last;
		if (!Cue.bOn) return false;
		// con repetición manda la espera, para que un salto corto no lo repita. Si el reloj volvió atrás, se empezó de nuevo
		if (bLoop ? Time < Cue.Next && Cue.Next <= Time + Cue.Every * Beat : bBefore) return false;
		Cue.Next = Time + Cue.Every * Beat;
		return true;
	}
}
