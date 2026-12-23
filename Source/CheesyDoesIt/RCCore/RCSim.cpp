#include "RCCore/RCSim.h"

#include <algorithm>
#include <cmath>

namespace rc
{
	double Clamp(double X, double A, double B) { return std::min(B, std::max(A, X)); }
	double Lerp(double A, double B, double T) { return A + (B - A) * T; }
	double Damp(double A, double B, double K, double Dt) { return Lerp(A, B, 1 - std::exp(-K * Dt)); }
	double Sign(double X) { return X > 0 ? 1.0 : X < 0 ? -1.0 : 0.0; }

	double Hypot(double A, double B)
	{
		A = std::fabs(A);
		B = std::fabs(B);
		const double Max = std::max(A, B);
		if (Max == 0) return 0;
		double Sum = 0, Comp = 0;
		for (const double Value : {A, B})
		{
			const double N = Value / Max;
			const double Summand = N * N - Comp;
			const double Prelim = Sum + Summand;
			Comp = (Prelim - Sum) - Summand;
			Sum = Prelim;
		}
		return std::sqrt(Sum) * Max;
	}

	const WheelStats& GetWheel(EWheel Wheel)
	{
		static const WheelStats Stats[] = {
			{7.2, 5.4, 1.0, 1.0},     // queso
			{9.0, 7.0, 0.72, 1.0},    // chapa
			{6.8, 5.4, 0.88, 1.13},   // ficha
			{6.2, 4.6, 1.4, 0.97}};   // dona
		return Stats[static_cast<int>(Wheel)];
	}

	static double SignOr1(double X) { return Sign(X != 0 ? X : 1); }

	static double TopAt(const Collider& C, double PZ)
	{
		return C.Y1 == C.Y0 ? C.Y0 : Lerp(C.Y0, C.Y1, Clamp((C.Z1 - PZ) / (C.Z1 - C.Z0), 0, 1));
	}

	static bool Inside(const Collider& C, double PX, double PZ)
	{
		if (C.Shape == EShape::Box) return PX >= C.X0 && PX <= C.X1 && PZ >= C.Z0 && PZ <= C.Z1;
		if (C.Shape == EShape::Cylinder) return (PX - C.CX) * (PX - C.CX) + (PZ - C.CZ) * (PZ - C.CZ) <= C.R * C.R;
		return false;
	}

	Sim::Sim(World& InWorld, EWheel InWheel, bool bInEasy)
		: W(&InWorld), K(GetWheel(InWheel)), bEasy(bInEasy), CP(InWorld.Start)
	{
		Spawn(CP);
		MoveWorld(0);
		ResetReactive();
	}

	void Sim::Spawn(const Respawn& At)
	{
		X = At.X; Y = At.Y; Z = At.Z; Yaw = At.Yaw;
		VX = VY = VZ = V = 0;
		Phi = DPhi = YawR = 0;
		bGround = true;
		On = -1;
		Charge = 0;
		bCharging = false;
		State = EState::Play;
		StT = 0;
		Coyote = 0;
		Air = 0;
		Grace = 1.2;
		bPressed = true;
		bNeedRelease = true;
	}

	/* Piezas que siguen el vals. El reloj es el de la simulación (Sim::T), no el del audio. */
	static double Smooth(double U) { return U <= 0 ? 0.0 : U >= 1 ? 1.0 : U * U * (3 - 2 * U); }
	static double Phase(double Time, double Beat, double Ph, double Cycle)
	{
		return std::fmod(std::fmod(Time / Beat + Ph, Cycle) + Cycle, Cycle);
	}

	double Sunk(const Mover& M, double Time)
	{
		const double B = Phase(Time, M.Beat, M.Ph, M.Cycle);
		return Smooth(B / M.Ramp) - Smooth((B - M.Down) / M.Ramp);
	}

	bool Warned(const Mover& M, double Time, double Lead)
	{
		const double B = Phase(Time, M.Beat, M.Ph, M.Cycle);
		return B > M.Cycle - Lead || B < M.Down;
	}

	double Opened(const Mover& M, double Time)
	{
		const double B = Phase(Time, M.Beat, M.Ph, 2 * M.Open + M.Hold + M.Shut);
		if (B < M.Open) return Smooth(B / M.Open);
		if (B < M.Open + M.Hold) return 1;
		if (B < 2 * M.Open + M.Hold) return 1 - Smooth((B - M.Open - M.Hold) / M.Open);
		return 0;
	}

	double CycleBeat(const Mover& M, double Time) { return Phase(Time, M.Beat, M.Ph, M.Cycle); }

	double Glided(const Mover& M, double Time)
	{
		const double B = CycleBeat(M, Time);
		return Smooth((B - M.Start) / M.Open) - Smooth((B - M.Start - M.Open - M.Hold) / M.Shut);
	}

	bool EdgeWarns(const Mover& M, double Time, bool bKey)
	{
		const double B = CycleBeat(M, Time), Go = M.Start + M.Open + M.Hold;
		if (bKey) return B > M.Start - 0.6 && B < Go;
		return (B > M.Start - 0.8 && B < M.Start + 0.1) || (B > Go - 0.6 && B < Go);
	}

	bool Leaving(const Mover& M, double Time, double Lead)
	{
		const double B = CycleBeat(M, Time), Go = M.Start + M.Open + M.Hold;
		return B > Go - Lead && B < Go + M.Shut;
	}

	void Sim::MoveWorld(double Dt)
	{
		for (size_t I = 0; I < W->Movers.size(); ++I)
		{
			Mover& M = W->Movers[I];
			if (M.Kind >= EMover::Pulley) continue; // los mueve StepReactive
			if (M.Kind == EMover::Pendulum)
			{
				const double A = std::sin(T * M.W + M.Ph) * std::asin(M.Amp / M.L);
				M.Angle = A;
				for (Collider& C : W->Cols)
				{
					if (C.Mover != static_cast<int>(I)) continue;
					C.CX = M.X + std::sin(A) * M.L;
					C.CY = M.Y - std::cos(A) * M.L;
					C.VX = std::cos(T * M.W + M.Ph) * M.W * M.Amp;
				}
				continue;
			}
			const double Off = M.Kind == EMover::Sink ? -M.Amp * Sunk(M, T) : M.Kind == EMover::Bellows ? -M.Amp * Opened(M, T) : M.Amp * (1 - std::cos(T * M.W));
			double A = M.Axis == 0 ? Off : 0, B = M.Axis == 1 ? Off : 0, D = M.Axis == 2 ? Off : 0;
			if (M.Kind == EMover::Glide)
			{
				const double Along = M.bBack ? 1 - Glided(M, T) : Glided(M, T);
				A = M.X * Along; B = M.Y * Along; D = M.Z * Along;
			}
			else if (M.Kind == EMover::Sway)
			{
				const double Turn = (T / M.Beat + M.Ph) * 3.14159265358979323846 * 2 / M.Cycle;
				A = M.X * std::sin(Turn); B = M.Y * std::sin(Turn + M.Lag); D = M.Z * std::sin(Turn);
			}
			const double DX = A - M.OX, DY = B - M.OY, DZ = D - M.OZ;
			M.OX = A; M.OY = B; M.OZ = D;
			for (Collider& C : W->Cols)
			{
				if (C.Mover != static_cast<int>(I)) continue;
				if (Dt != 0)
				{
					C.VX = DX / Dt;
					C.VY = DY / Dt;
					C.VZ = DZ / Dt;
				}
				if (C.Shape == EShape::Box)
				{
					C.X0 += DX; C.X1 += DX;
					C.Z0 += DZ; C.Z1 += DZ;
				}
				else
				{
					C.CX += DX;
					C.CZ += DZ;
				}
				C.Y0 += DY; C.Y1 += DY; C.Bot += DY;
			}
		}
	}

	/* Plataformas que reaccionan a quien se sube: la polea de dos cestas y el globo.
	   Traducción de level_gadgets.js; se prueban con Tests/parity.cpp. */
	constexpr double PulleyBrake = 7.0;    // frenado cuando pesan igual
	constexpr double PulleyKick = 0.06;    // cuánto cede la cesta al caer encima
	constexpr double PulleyThrow = 1.1;    // cuánto lanza al de la otra cesta

	static void ShiftColliders(World& W, int Index, double DY, double DZ, double VelY, double VelZ)
	{
		for (Collider& C : W.Cols)
		{
			if (C.Mover != Index) continue;
			C.Y0 += DY; C.Y1 += DY; C.Bot += DY;
			C.Z0 += DZ; C.Z1 += DZ;
			C.VY = VelY;
			C.VZ = VelZ;
		}
	}

	int Sim::Riders(int MoverIndex) const
	{
		int Count = 0;
		const auto Rides = [&](const Sim& S)
		{
			return S.State == EState::Play && S.bGround && S.On >= 0 && W->Cols[S.On].Mover == MoverIndex;
		};
		if (W->Sims.empty()) return Rides(*this) ? 1 : 0;
		for (const Sim* S : W->Sims) Count += Rides(*S) ? 1 : 0;
		return Count;
	}

	void Sim::ResetReactive()
	{
		for (int I = 0; I < static_cast<int>(W->Movers.size()); ++I)
		{
			Mover& M = W->Movers[I];
			if (M.Kind == EMover::Pulley)
			{
				ShiftColliders(*W, I, -M.Pos, 0, 0, 0);
				ShiftColliders(*W, I + 1, M.Pos, 0, 0, 0);
				W->Movers[I + 1].OY = 0;
			}
			else if (M.Kind == EMover::Balloon) ShiftColliders(*W, I, 0, M.Pos, 0, 0);
			else continue;
			M.Pos = M.Vel = M.Empty = M.OY = M.OZ = 0;
			M.bSackDown = false;
			M.Dir = 0;
		}
	}

	// ida y vuelta con descanso en los dos extremos; Rest = parte del ciclo que espera al salir
	static double There(double Time, double Cycle, double Rest)
	{
		const double C = std::fmod(Time, Cycle) / Cycle, Ride = 0.5 - Rest;
		return C < 0.5 ? Smooth((C - Rest) / Ride) : 1 - Smooth((C - 0.5 - Rest) / Ride);
	}

	void Sim::StepTimetable(double Dt)
	{
		for (int I = 0; I < static_cast<int>(W->Movers.size()); ++I)
		{
			Mover& M = W->Movers[I];
			if (M.Kind != EMover::Pulley && M.Kind != EMover::Balloon) continue;
			const bool bPulley = M.Kind == EMover::Pulley;
			const double Next = M.Range * (bPulley ? There(T, W->PulleyCycle, 0.2) : There(T, W->BalloonCycle, 0.16));
			const double Delta = Next - M.Pos;
			M.Pos = Next;
			M.Vel = Delta / Dt;
			if (bPulley)
			{
				M.OY = Next;
				W->Movers[I + 1].OY = -Next;
				ShiftColliders(*W, I, Delta, 0, M.Vel, 0);
				ShiftColliders(*W, I + 1, -Delta, 0, -M.Vel, 0);
			}
			else
			{
				M.OZ = -Next;
				ShiftColliders(*W, I, 0, -Delta, 0, -M.Vel);
			}
		}
	}

	void Sim::StepReactive(double Dt)
	{
		if (W->bTimetable) return StepTimetable(Dt);
		for (int I = 0; I < static_cast<int>(W->Movers.size()); ++I)
		{
			Mover& M = W->Movers[I];
			if (M.Kind == EMover::Pulley)
			{
				const int A = Riders(I), B = Riders(I + 1);
				// el saco cae en B cuando alguien sube a A; si A queda vacía un rato, todo vuelve a su sitio
				if (M.bSack)
				{
					if (A > 0) { M.bSackDown = true; M.Empty = 0; }
					else if (M.bSackDown && (M.Empty += Dt) > M.Wait) M.bSackDown = false;
				}
				const bool bSackOnB = M.bSack && M.bSackDown;
				int Weight = B + (bSackOnB ? 1 : 0) - A;
				if (A == 0 && B == 0 && !bSackOnB) Weight = M.Pos > 0 ? -1 : 0;
				if (Weight != 0) M.Vel = std::max(-M.VMax, std::min(M.VMax, M.Vel + Weight * M.Acc * Dt));
				else
				{
					const double Brake = PulleyBrake * Dt;
					M.Vel = std::fabs(M.Vel) < Brake ? 0 : M.Vel - Sign(M.Vel) * Brake;
				}
				double Next = M.Pos + M.Vel * Dt;
				if (Next < 0) { Next = 0; M.Vel = 0; }
				if (Next > M.Range) { Next = M.Range; M.Vel = 0; }
				const double Delta = Next - M.Pos;
				M.Pos = Next;
				M.OY = Next;
				W->Movers[I + 1].OY = -Next;
				ShiftColliders(*W, I, Delta, 0, Delta / Dt, 0);
				ShiftColliders(*W, I + 1, -Delta, 0, -Delta / Dt, 0);
			}
			else if (M.Kind == EMover::Balloon)
			{
				if (Riders(I) > 0) { M.Empty = 0; M.Dir = 1; }
				else if ((M.Empty += Dt) > M.Wait) M.Dir = -1;
				const double End = M.Dir > 0 ? M.Range : 0, Left = std::fabs(End - M.Pos);
				const double Goal = Sign(End - M.Pos) * std::min(M.VMax, std::sqrt(2 * M.Acc * Left)); // frena justo al llegar
				M.Vel += std::max(-M.Acc * Dt, std::min(M.Acc * Dt, Goal - M.Vel));
				double Next = M.Pos + M.Vel * Dt;
				if (Next > M.Range || Next < 0 || Left < 0.004)
				{
					Next = Left < 0.004 ? End : std::max(0.0, std::min(M.Range, Next));
					M.Vel = 0;
				}
				const double Delta = Next - M.Pos;
				M.Pos = Next;
				M.OZ = -Next;
				ShiftColliders(*W, I, 0, -Delta, 0, -Delta / Dt);
			}
		}
	}

	// Al aterrizar con fuerza tu cesta cede, y quien esté quieto en la otra sale despedido.
	void Sim::LandReactive(double Impact)
	{
		if (Impact < 1.5 || On < 0 || W->bTimetable) return;
		const int Index = W->Cols[On].Mover;
		if (Index < 0) return;
		const EMover Kind = W->Movers[Index].Kind;
		if (Kind != EMover::Pulley && Kind != EMover::PulleyMate) return;
		const bool bOnA = Kind == EMover::Pulley;
		W->Movers[bOnA ? Index : Index - 1].Vel = (bOnA ? -1 : 1) * Impact * PulleyKick;
		if (Impact <= 3.5) return;
		const int Other = bOnA ? Index + 1 : Index - 1;
		for (Sim* S : W->Sims)
		{
			if (S == this || !S->bGround || S->On < 0 || W->Cols[S->On].Mover != Other) continue;
			S->VY = Impact * PulleyThrow;
			S->bGround = false;
			S->Y += 0.02;
			S->bJumped = true;
			S->Emit(EEvent::Launch, S->VY);
		}
	}

	double Sim::Support(double PX, double PZ, double Limit)
	{
		double Best = NoSupport;
		int Index = -1;
		const double SX = std::sin(Yaw), SZ = -std::cos(Yaw);
		for (int I = -5; I <= 5; ++I)
		{
			const double D = I * 0.104, QX = PX + SX * D, QZ = PZ + SZ * D;
			const double Lift = std::sqrt(Radius * Radius - D * D) - Radius;
			for (size_t J = 0; J < W->Cols.size(); ++J)
			{
				const Collider& C = W->Cols[J];
				if (C.Shape == EShape::Sphere || !Inside(C, QX, QZ)) continue;
				const double H = TopAt(C, QZ);
				if (H <= Limit && H + Lift > Best)
				{
					Best = H + Lift;
					Index = static_cast<int>(J);
				}
			}
		}
		SupportIndex = Index;
		return Best;
	}

	void Sim::Fall()
	{
		if (State != EState::Play) return;
		State = EState::Fall;
		StT = 0;
		if (!bDone) ++Falls;
		bCharging = false;
		Charge = 0;
		Side = SignOr1(Phi);
		DPhi = Side * std::max(2.0, std::fabs(DPhi));
		Emit(EEvent::Fall);
	}

	// Ayuda de aterrizaje, solo en Asistido: si al caer va a errar por poco una plataforma que tiene delante,
	// empuja un poco hacia ella. Nunca tira hacia atrás ni hacia plataformas móviles. Copia de assist() en p4.js.
	void Sim::Assist(double Dt)
	{
		constexpr double Reach = 1.1, Inset = 0.45, Accel = 9;
		if (!bEasy || State != EState::Play || bDone || bGround || VY > 1.5) return;
		double Best = 1e9, AX = 0, AZ = 0;
		for (int I = 0; I < 21; ++I)
		{
			const double Ahead = 0.04 + I * 0.06, FallV = VY - Gravity * Ahead;
			if (FallV > 0) continue;
			const double PY = Y + VY * Ahead - Gravity * Ahead * Ahead / 2, NextY = PY + FallV * 0.06;
			const double PX = X + VX * Ahead, PZ = Z + VZ * Ahead;
			for (const Collider& C : W->Cols)
			{
				if (C.Shape == EShape::Sphere || C.bLost || C.Mover >= 0 || C.Y1 > PY + 0.03 || C.Y1 < NextY) continue;
				double TX, TZ;
				if (C.Shape == EShape::Box)
				{
					const double Width = C.X1 - C.X0, Depth = C.Z1 - C.Z0;
					if (Width < 1 || Depth < 1) continue;
					const double MX = std::min(Inset, Width / 2), MZ = std::min(Inset, Depth / 2);
					TX = Clamp(PX, C.X0 + MX, C.X1 - MX);
					TZ = Clamp(PZ, C.Z0 + MZ, C.Z1 - MZ);
				}
				else
				{
					if (C.R < 0.8) continue;
					const double DX = PX - C.CX, DZ = PZ - C.CZ, D = Hypot(DX, DZ), R = C.R - Inset, S = D > R ? R / D : 1;
					TX = C.CX + DX * S;
					TZ = C.CZ + DZ * S;
				}
				const double D = Hypot(TX - PX, TZ - PZ);
				if (D < 1e-3) return;
				if (D < Reach + Inset && D < Best - 1e-6)
				{
					Best = D;
					AX = (TX - PX) / Ahead;
					AZ = (TZ - PZ) / Ahead;
				}
			}
		}
		if (Best > 1e8 || AX * VX + AZ * VZ < -1e-6) return;
		const double S = std::min(1.0, Accel * Dt / Hypot(AX, AZ));
		VX += AX * S;
		VZ += AZ * S;
	}

	void Sim::Step(double Dt, Input In)
	{
		// Tras una caída de lado se vuelve solo a los .95 s, o desde .3 s con una pulsación nueva.
		const bool bPress = In.bJump || std::fabs(In.Steer) > 0.5 || In.bGo || In.bBrake;
		if (State == EState::Fall && ((bPress && !bPressed && StT >= 0.3) || StT >= 0.95)) StT = 1.71;
		bPressed = bPress;
		if (bNeedRelease)
		{
			if (In.bJump) In.bJump = false;
			else bNeedRelease = false;
		}
		StepDt = Dt;
		T += Dt;
		// en un mundo compartido las piezas las mueve solo el primero: si no, avanzarían una vez por ratón en cada paso
		if (W->Sims.empty() || W->Sims.front() == this)
		{
			MoveWorld(Dt);
			StepReactive(Dt);
		}
		if (!bStarted && (In.bGo || In.bBrake || In.Steer != 0 || In.bJump || In.Bal != 0)) bStarted = true;
		if (bStarted && !bDone) Time += Dt;
		const double SX = std::sin(Yaw), SZ = -std::cos(Yaw), RX = -SZ, RZ = SX;
		double Fwd = VX * SX + VZ * SZ, Lat = VX * RX + VZ * RZ;
		const bool bPlay = State == EState::Play;
		if (Grace > 0) Grace -= Dt;
		if (!bPlay)
		{
			StT += Dt;
			In = Input();
		}
		const double Steer = Clamp(In.Steer, -1, 1), Bal = Clamp(In.Bal, -1, 1);

		// salto cargado
		if (bPlay)
		{
			// mantener apretado al aterrizar empieza la carga en ese mismo paso
			if (In.bJump && !bCharging && (bGround || (Coyote > 0 && !bJumpHeld)))
			{
				bCharging = true;
				Charge = 0;
				Emit(EEvent::Charge);
			}
			if (bCharging)
			{
				Charge = std::min(1.0, Charge + Dt / 0.85);
				if (!In.bJump)
				{
					if (Coyote > 0)
					{
						VY = (3.9 + 5.1 * Charge) * std::sqrt(K.Jump) + std::max(0.0, On >= 0 ? W->Cols[On].VY : 0.0);
						if (On >= 0)
						{
							const Collider& Base = W->Cols[On];
							Fwd += Base.VX * SX + Base.VZ * SZ;
							Lat += Base.VX * RX + Base.VZ * RZ;
						}
						bGround = false;
						Coyote = 0;
						Y += 0.02;
						bJumped = true;
						Emit(EEvent::Jump, Charge);
					}
					bCharging = false;
					Charge = 0;
				}
				else if (Coyote <= 0 && !bGround)
				{
					bCharging = false;
					Charge = 0;
				}
			}
			bJumpHeld = In.bJump;
		}

		if (bGround)
		{
			Coyote = 0.13;
			Air = 0;
			const double VM = K.V * (bCharging ? 0.86 : 1);
			if (In.bGo) Fwd += Fwd < 0 ? 10 * Dt : K.A * std::max(0.0, 1 - (Fwd / VM) * (Fwd / VM)) * Dt;
			if (In.bBrake) Fwd -= Fwd > 0.05 ? 9.5 * Dt : K.A * 0.75 * std::max(0.0, 1 - (Fwd / 3.6) * (Fwd / 3.6)) * Dt;
			Fwd -= Fwd * (In.bGo || In.bBrake ? 0.12 : 0.42) * Dt;
			if (bDone) Fwd *= std::exp(-5 * Dt);
			if (!bPlay) Fwd -= Fwd * 3.2 * Dt;
			Lat *= std::exp(-(bPlay ? 10 : 4) * Dt);
			const double YR = Steer * W->TurnScale * Lerp(1.75, 1.28, Clamp(std::fabs(Fwd) / K.V, 0, 1)) + (bPlay ? Phi * 0.42 * Clamp(Fwd / 3, -1, 1) : 0);
			YawR = Damp(YawR, YR, 9, Dt);
		}
		else
		{
			Coyote -= Dt;
			Air += Dt;
			VY -= Gravity * Dt;
			YawR = Damp(YawR, Steer * 0.55, 4, Dt);
			Lat += Steer * 3.2 * Dt;
			if (In.bGo) Fwd += W->AirPush * Dt;
			if (In.bBrake) Fwd -= 3 * Dt;
		}

		// equilibrio
		if (bPlay)
		{
			const double St = (bEasy ? 9.5 : 3.7) * K.Stab + (bEasy ? 2.2 : 1.7) * std::fabs(Fwd) * K.Stab;
			const double Tgt = Clamp(YawR * Fwd * 0.052, -0.5, 0.5);
			const double Wob = (std::sin(T * 2.1) + std::sin(T * 3.7 + 1)) * (bStarted ? (bEasy ? 0.12 : 0.55) : 0);
			if (bGround) DPhi += (5.2 * std::sin(Phi) - (Grace > 0 ? 14 : St) * (Phi - Tgt) - (bEasy ? 3.4 : 2.3) * DPhi + Bal * (bEasy ? 4.2 : 5) + Wob) * Dt;
			else DPhi += (Bal * 6.5 + Steer * 1.1 - (bEasy ? 3.6 : 0.7) * Phi - 1.1 * DPhi) * Dt;
			Phi += DPhi * Dt;
			if (std::fabs(Phi) > LeanLimit()) Fall();
		}
		else if (State == EState::Fall)
		{
			DPhi += Side * 9 * std::fabs(std::sin(Phi)) * Dt;
			Phi += DPhi * Dt;
			if (std::fabs(Phi) > 1.5708)
			{
				Phi = Side * 1.5708;
				if (std::fabs(DPhi) > 1.2) Emit(EEvent::Thud, 0.5);
				DPhi *= -0.28;
			}
		}

		Yaw += YawR * Dt;
		if (bGround)
		{
			const double A = std::sin(Yaw), B = -std::cos(Yaw);
			VX = A * Fwd - B * Lat;
			VZ = B * Fwd + A * Lat;
		}
		else
		{
			VX = SX * Fwd + RX * Lat;
			VZ = SZ * Fwd + RZ * Lat;
		}
		{
			const Collider* Carry = bGround && On >= 0 ? &W->Cols[On] : nullptr;
			X += (VX + (Carry ? Carry->VX : 0)) * Dt;
			Z += (VZ + (Carry ? Carry->VZ : 0)) * Dt;
			if (Carry && Carry->VY != 0) Y += Carry->VY * Dt;
		}
		Assist(Dt);
		if (!bGround) Duck();
		Walls();
		if (!bGround) Duck(); // lo fijo pudo meterlo de vuelta bajo la pieza

		// apoyo
		const double PS = Support(X, Z, Y + StepHeight);
		const int NewOn = SupportIndex;
		if (bGround)
		{
			const double D = PS - Y, Sp = Hypot(VX, VZ);
			if (D < -(0.05 + Sp * Dt * 1.3))
			{
				bGround = false;
				if (On >= 0 && W->Cols[On].Mover >= 0 && W->Movers[static_cast<size_t>(W->Cols[On].Mover)].Kind == EMover::Balloon)
				{
					// al salir rodando del globo conserva su velocidad, igual que al saltar. Las piezas del vals no: los cielos están medidos sin eso
					VX += W->Cols[On].VX;
					VZ += W->Cols[On].VZ;
				}
				On = -1;
				VY = Clamp(VYSmooth, -3, 4.6);
			}
			else
			{
				const double FX = std::sin(Yaw), FZ = -std::cos(Yaw), E = 0.06;
				const double A = Support(X + FX * E, Z + FZ * E, Y + StepHeight);
				const double B = Support(X - FX * E, Z - FZ * E, Y + StepHeight);
				const double Sl = A > -1e8 && B > -1e8 ? Clamp((A - B) / (2 * E), -1.1, 1.1) : B > -1e8 && A < -1e8 ? -1 : A > -1e8 && B < -1e8 ? 1 : 0;
				const double G = -Gravity * 0.55 * Sl / (1 + Sl * Sl) * Dt;
				VX += FX * G;
				VZ += FZ * G;
				VYSmooth = Lerp(VYSmooth, Clamp(D / Dt, -6, 6), 1 - std::exp(-16 * Dt));
				Y = D > 0 ? std::min(PS, Y + std::max(4.0, Sp * 1.5) * Dt) : PS;
				On = NewOn;
				VY = 0;
			}
		}
		else
		{
			Rise(Dt);
			// una pieza que sube más deprisa que el ratón lo recoge. El prototipo no lo hace y la bandeja de Japón lo atraviesa
			const double Lift = NewOn >= 0 && W->Cols[NewOn].Mover >= 0 ? std::max(0.0, W->Cols[NewOn].VY) : 0;
			if ((VY <= 0 || VY < Lift) && PS > -1e8 && Y <= PS)
			{
				const double Imp = VY <= 0 ? -VY : Lift - VY;
				Y = PS;
				bGround = true;
				On = NewOn;
				if (On >= 0)
				{
					VX -= W->Cols[On].VX;
					VZ -= W->Cols[On].VZ;
				}
				VY = 0;
				VYSmooth = 0;
				bJumped = false;
				const double S2 = VX * -(-std::cos(Yaw)) + VZ * std::sin(Yaw);
				if (bPlay)
				{
					DPhi += (Phi * Imp * 0.28 + S2 * 0.42 + (std::sin(T * 91) * 0.05 * Imp)) * (bEasy ? 0.6 : 1);
					if (Imp > 12.5) DPhi += (Phi < 0 ? -1 : 1) * (Imp - 12) * 0.8;
				}
				if (Imp > 1.5) Emit(EEvent::Land, Imp);
				LandReactive(Imp);
				if (On >= 0 && W->Cols[On].bLost && bPlay) Emit(EEvent::Lost);
			}
		}

		V = VX * std::sin(Yaw) - VZ * std::cos(Yaw);
		if (bGround || !bPlay) Spin += V * Dt / Radius;
		else Spin += V * Dt / Radius * 0.9;
		if (bPlay && !bDone) Triggers();
		if (State != EState::Void && (Pinched() || Y < (W->Drop > 0 ? std::max(W->Floor, CP.Y - W->Drop) : W->Floor)))
		{
			Emit(EEvent::Void);
			if (bPlay && !bDone) ++Falls;
			State = EState::Void;
			StT = 0;
		}
		if ((State == EState::Fall && StT > 1.7) || (State == EState::Void && StT > 0.45))
		{
			if (State == EState::Void || !bGround)
			{
				Spawn(CP);
				Emit(EEvent::Respawn);
			}
			else
			{
				Respawn Here;
				Here.X = X; Here.Y = Y; Here.Z = Z; Here.Yaw = Yaw;
				Spawn(Here);
				Emit(EEvent::GetUp);
			}
		}
	}

	// ¿Cae por una rendija que una pieza móvil acaba de cerrar, como la del funicular al llegar al andén? Ya no cabe ni puede salir:
	// se pierde ahí mismo, como en el vacío, en vez de seguir cayendo metido en la pieza
	bool Sim::Pinched() const
	{
		if (bGround || VY >= 0) return false;
		// cuánto queda dentro (positivo) o fuera (negativo) un punto de una caja que le llega más arriba de los pies
		const auto Depth = [this](const Collider& C, double PX, double PZ)
		{
			if (C.Shape != EShape::Box || C.Bot > Y + 1.4 || std::max(C.Y0, C.Y1) <= Y + StepHeight) return -1e9;
			return std::min(std::min(PX - C.X0, C.X1 - PX), std::min(PZ - C.Z0, C.Z1 - PZ));
		};
		const double FX = std::sin(Yaw) * 0.35, FZ = -std::cos(Yaw) * 0.35; // los mismos tres puntos que usa Walls
		for (const Collider& C : W->Cols)
		{
			if (C.Mover < 0 || W->Movers[static_cast<size_t>(C.Mover)].Kind != EMover::Glide || Depth(C, X, Z) <= 0.05) continue;
			for (const Collider& Fixed : W->Cols)
				if (Fixed.Mover < 0)
					for (int I = -1; I < 2; ++I)
						if (Depth(Fixed, X + FX * I, Z + FZ * I) > -0.21) return true;
		}
		return false;
	}

	// Sube o cae. Al saltar debajo de algo topa con la cabeza: sin esto entraba en la pieza y Walls lo sacaba de lado de golpe
	void Sim::Rise(double Dt)
	{
		constexpr double Head = 1.5; // la misma altura que usa Walls
		double Next = Y + VY * Dt;
		if (VY > 0)
		{
			const double FX = std::sin(Yaw), FZ = -std::cos(Yaw);
			for (const Collider& C : W->Cols)
			{
				if (C.Shape == EShape::Sphere || C.Bot <= Y + Head || C.Bot > Next + Head) continue;
				if (!Inside(C, X, Z) && !Inside(C, X + FX * 0.35, Z + FZ * 0.35) && !Inside(C, X - FX * 0.35, Z - FZ * 0.35)) continue;
				Next = std::max(Y, C.Bot - Head - 0.001);
				VY = 0;
			}
		}
		Y = Next;
	}

	// Un techo que baja sobre un ratón en el aire, o que se le cruza por la cabeza, lo empuja hacia abajo, no hacia un lado
	void Sim::Duck()
	{
		constexpr double Head = 1.5;
		for (const Collider& C : W->Cols)
		{
			if (C.Shape == EShape::Sphere || C.Mover < 0 || (C.VY >= 0 && C.VX == 0 && C.VZ == 0) || C.Bot > Y + Head || C.Bot < Y + Head - 0.3 || !Inside(C, X, Z)) continue;
			Y = C.Bot - Head - 0.001;
			VY = std::min({VY, C.VY, 0.0});
		}
	}

	void Sim::Walls()
	{
		const double FX = std::sin(Yaw), FZ = -std::cos(Yaw), Foot = Y;
		// los discos que se hunden empujan primero: así lo fijo tiene la última palabra y no meten al ratón en un tejado
		const auto Sinks = [this](const Collider& C)
		{
			if (C.Mover < 0) return false;
			const EMover Kind = W->Movers[static_cast<size_t>(C.Mover)].Kind;
			return Kind == EMover::Sink || Kind == EMover::Glide; // un toldo que se recoge tampoco lo mete en la fachada
		};
		for (int Pass = 0; Pass < 2; ++Pass)
		for (const Collider& C : W->Cols)
		{
			if (Sinks(C) != (Pass == 0)) continue;
			for (int I = -1; I < 2; ++I)
			{
				const double R = 0.2, PX = X + FX * 0.35 * I, PZ = Z + FZ * 0.35 * I;
				double NX = 0, NZ = 0, Pen = 0;
				if (C.Shape == EShape::Sphere)
				{
					const double DY = C.CY - (Foot + 0.8);
					if (std::fabs(DY) > 1.25) continue;
					const double DX = PX - C.CX, DZ = PZ - C.CZ;
					double D = Hypot(DX, DZ);
					if (D == 0) D = 1e-3;
					const double Reach = C.R + 0.28, High = std::max(0.0, std::fabs(DY) - 0.7);
					const double RR = std::sqrt(std::max(0.0, Reach * Reach - High * High));
					if (D >= RR) continue;
					NX = DX / D;
					NZ = DZ / D;
					Pen = RR - D;
					const double Hit = (VX - C.VX) * NX + VZ * NZ;
					Push(NX, NZ, Pen);
					if (Hit < 0 && !(HitUntil > T))
					{
						HitUntil = T + 0.4;
						VX -= NX * (Hit * 1.3 - 1.5);
						VZ -= NZ * (Hit * 1.3 - 1.5);
						const double RT = NX * -FZ + NZ * FX;
						DPhi += RT * std::min(4.2, 1.5 + std::fabs(Hit) * 0.55) * (bEasy ? 0.75 : 1);
						Emit(EEvent::Bump, std::fabs(Hit));
					}
					continue;
				}
				if (C.Bot > Foot + 1.5) continue;
				if (C.Shape == EShape::Box)
				{
					const double QX = Clamp(PX, C.X0, C.X1), QZ = Clamp(PZ, C.Z0, C.Z1);
					if (TopAt(C, QZ) <= Foot + StepHeight) continue;
					const double DX = PX - QX, DZ = PZ - QZ, D2 = DX * DX + DZ * DZ;
					if (D2 >= R * R) continue;
					if (D2 > 1e-9)
					{
						const double D = std::sqrt(D2);
						NX = DX / D;
						NZ = DZ / D;
						Pen = R - D;
					}
					else
					{
						const double Gap[4] = {PX - C.X0, C.X1 - PX, PZ - C.Z0, C.Z1 - PZ};
						int J = 0;
						for (int N = 1; N < 4; ++N)
							if (Gap[N] < Gap[J]) J = N;
						NX = J == 0 ? -1 : J == 1 ? 1 : 0;
						NZ = J == 2 ? -1 : J == 3 ? 1 : 0;
						Pen = Gap[J] + R;
					}
				}
				else
				{
					if (C.Y0 <= Foot + StepHeight) continue;
					const double DX = PX - C.CX, DZ = PZ - C.CZ;
					double D = Hypot(DX, DZ);
					if (D == 0) D = 1e-3;
					if (D >= C.R + R) continue;
					NX = DX / D;
					NZ = DZ / D;
					Pen = C.R + R - D;
				}
				Push(NX, NZ, Pen);
				const double VN = (VX - C.VX) * NX + (VZ - C.VZ) * NZ;
				if (VN < 0)
				{
					const double E = VN < -2 ? 1.28 : 1;
					VX -= NX * VN * E;
					VZ -= NZ * VN * E;
					const double RT = NX * -FZ + NZ * FX;
					const double DN = FX * NX + FZ * NZ;
					if (bGround && State == EState::Play) Yaw += (RT > 0 ? 1 : -1) * -DN * std::max(0.0, 1 - DN * DN / 0.64) * 15 * StepDt;
					if (VN < -1.2 && State == EState::Play)
					{
						DPhi += (RT * VN * 0.32 + (VN < -5 ? SignOr1(Phi) * (-VN - 4.4) * 0.7 : 0)) * (bEasy ? 0.6 : 1);
						Emit(EEvent::Bump, -VN);
					}
				}
			}
		}
	}

	void Sim::Triggers()
	{
		for (size_t I = 0; I < W->Bits.size(); ++I)
		{
			Bit& B = W->Bits[I];
			if (!B.bGot && Hypot(B.X - X, B.Z - Z) < 0.75 && B.Y > Y - 0.5 && B.Y < Y + 2.5)
			{
				B.bGot = true;
				Emit(EEvent::Bit, static_cast<double>(I));
			}
		}
		for (size_t I = 0; I < W->Checks.size(); ++I)
		{
			const Respawn& C = W->Checks[I];
			if (static_cast<int>(I) > CheckIndex && bGround && std::fabs(C.Y - Y) < 0.4 && Hypot(C.X - X, C.Z - Z) < C.R)
			{
				CheckIndex = static_cast<int>(I);
				CP = C;
				Emit(EEvent::Check, static_cast<double>(I));
			}
		}
		const Goal& G = W->Finish;
		if (G.bValid && bGround && std::fabs(Y - G.Y) < 0.5 && Hypot(G.X - X, G.Z - Z) < G.R)
		{
			bDone = true;
			Emit(EEvent::Goal);
		}
	}
}
