#include "RCCore/RCLife.h"

#include <algorithm>
#include <cmath>

#include "RCCore/RCRig.h"

namespace rc
{
	namespace
	{
		constexpr double LifePi = 3.141592653589793, LifeTau = LifePi * 2;
		double Ramp(double A, double B, double X)
		{
			X = Clamp((X - A) / (B - A), 0, 1);
			return X * X * (3 - 2 * X);
		}
	}

	void Life::Cue(ECue What, double A, double B, int Kind)
	{
		switch (What)
		{
		case ECue::Jump:
			SquashV += 2.4 + 2.6 * A;
			Charge = A;
			Relief = 0;
			for (double& V : EarOV) V += 5 + 4 * A;
			TailXV -= 2 * A;
			break;
		case ECue::Land:
			SquashV -= std::min(5.5, A * 0.55);
			for (int I = 0; I < 2; ++I)
			{
				EarOV[I] += std::min(13.0, A * 1.3);
				EarXV[I] -= std::min(8.0, A * 0.7);
			}
			TailXV += std::min(3.0, A * 0.25);
			if (A > 3 && std::fabs(B) < 0.14 && Charge >= 0.85) { ReliefKind = 2; Relief = 1; }
			else if (A > 6.5 && std::fabs(B) < 0.3) { ReliefKind = 1; Relief = 1; }
			Charge = 0;
			break;
		case ECue::Bump:
			Scare = 0.5;
			ScarePause = 1;
			SquashV -= 2.5;
			for (double& V : EarOV) V -= 9;
			break;
		case ECue::Fly:
			FallKind = Kind % 4;
			FlyT = Roll = RestT = Relief = Scare = 0;
			Gesture = EGesture::None;
			bNearMiss = false;
			SquashV += 3;
			break;
		case ECue::Thud:
			RestT = 1e-6;
			SquashV -= 6;
			for (double& V : EarOV) V += 12;
			break;
		case ECue::Back:
			Shake = 0.6;
			Drop = 0.3;
			Roll = RestT = Relief = Danger = Panic = 0;
			SquashV += 2;
			bNearMiss = false;
			break;
		case ECue::Gesture:
			Gesture = static_cast<EGesture>(Kind);
			GestureT = 0;
			GestureFor = A;
			if (Gesture == EGesture::Flat) { Squash = -0.5; SquashV = 0; }
			break;
		}
	}

	void Life::Pose(MouseRig& M, const PoseInput& O, double Dt)
	{
		const int N = std::max(1, static_cast<int>(std::ceil(Dt * 120 - 1e-9)));
		const double D = Dt / N;
		T += Dt;
		const bool bFree = !O.bFlying && !O.bDone;

		// ---------- qué está sintiendo ----------
		const double Risk = bFree && O.bGround ? Ramp(Danger0, Danger1, std::fabs(O.Lean) / O.Limit + 0.1 * std::max(0.0, O.LeanV * Sign(O.Lean))) : 0;
		Danger = Damp(Danger, Risk, Risk > Danger ? 20 : 5, Dt);
		const bool bDropping = bFree && !O.bGround && O.VY < (O.bJumped ? -10.5 : -5);
		Panic = Damp(Panic, bDropping ? 1 : 0, bDropping ? 14 : 10, Dt);
		ScarePause = std::max(0.0, ScarePause - Dt);
		Scare = std::max(0.0, Scare - Dt);
		Shake = std::max(0.0, Shake - Dt);
		if (Risk > 0.35 && ScarePause <= 0 && bFree)
		{
			Scare = 0.45;
			ScarePause = 1.6;
			SquashV += 3;
			for (double& V : EarOV) V -= 11;
		}
		if (Danger > 0.6) bNearMiss = true;
		if (bNearMiss && Danger < 0.12 && bFree && O.bGround)
		{
			bNearMiss = false;
			if (!O.bSqueeze) { Relief = 1; ReliefKind = 1; }
		}
		const bool bSmooth = bFree && O.bGround && !O.bSqueeze && Danger < 0.15 && Panic < 0.05;
		Calm = bSmooth ? Calm + Dt : 0;
		Still = bSmooth && std::fabs(O.Run) < 0.3 && std::fabs(O.Steer) < 0.15 ? Still + Dt : 0;
		Relief = std::max(0.0, Relief - Dt / (ReliefKind == 2 ? 0.85 : 1));
		if (Gesture != EGesture::None)
		{
			GestureT += Dt;
			if (GestureT >= GestureFor || O.bFlying) Gesture = EGesture::None;
		}
		Finish = O.bDone ? Finish + Dt : 0;
		if (O.bFlying) FlyT += Dt;
		if (RestT > 0) RestT += Dt;
		if (Dt > 0)
		{
			Accel = Damp(Accel, Clamp((O.Run - LastV) / Dt, -14, 14), 9, Dt);
			LastV = O.Run;
		}
		// los gestos entran en 0,08 s y salen en 0,18 s; perder el equilibrio los apaga
		const auto Doing = [this](EGesture K) { return Gesture == K ? std::min({1.0, GestureT / 0.08, (GestureFor - GestureT) / 0.18}) * (1 - Danger) : 0.0; };
		const double GWave = Doing(EGesture::Wave), GFist = Doing(EGesture::Fist), GSad = Doing(EGesture::Sad), GFlat = Doing(EGesture::Flat), GClap = Doing(EGesture::Clap), GAngry = Doing(EGesture::Angry);
		// quieto: a los 1,4 s se da vuelta y saluda; luego baila el vals en el sitio
		const double QC = Still > 1.4 ? std::fmod(Still - 1.4, 9) : -1;
		const double QWave = QC >= 0 ? Ramp(0, 0.25, QC) * (1 - Ramp(2.4, 2.8, QC)) : 0, QDance = QC >= 0 ? Ramp(2.6, 3.2, QC) * (1 - Ramp(8.4, 9, QC)) : 0;
		const double F1 = O.bDone ? 1 - Ramp(1, 1.25, Finish) : 0, F2 = O.bDone ? Ramp(1.05, 1.3, Finish) : 0;
		Dance = Damp(Dance, F2 > 0 ? 1 : QDance > 0 ? QDance : Calm > 1.5 ? 0.42 : 0, 5, Dt);
		const double B = Dance, Pulse = std::fmod(O.Beat, 3), Sway = std::sin(O.Beat * LifeTau / 6), One = std::pow(std::max(0.0, std::cos(Pulse * LifeTau / 3)), 2);
		const double RE = Relief > 0 && Gesture == EGesture::None ? std::min({1.0, Relief / 0.18, (1 - Relief) / 0.1}) : 0, R1 = ReliefKind == 1 ? RE : 0, R2 = ReliefKind == 2 ? RE : 0;

		// ---------- pasos ----------
		Hug = Damp(Hug, O.Hug * (1 - Panic), 14, Dt);
		const double H = Hug, S = 1 - H, Speed1 = Clamp(std::fabs(O.Run) / 6, 0, 1), Walk = Ramp(0, 1.2, std::fabs(O.Run)), P0 = Phase;
		Phase += O.Run * Step / (1 + std::fabs(O.Run) / StepV) * Dt;
		const double P = Phase;
		if (std::floor(P / LifePi) != std::floor(P0 / LifePi) && S > 0.5)
			for (double& V : EarOV) V += 1.2 + 1.5 * Speed1;

		// ---------- resortes ----------
		const double Ch = O.bSqueeze ? O.Charge : 0, Alert = std::max({Scare > 0 ? 1.0 : 0.0, Danger, Panic}), Side = O.Steer * O.Run;
		const double EarOTo = Clamp(O.VY * 0.07, -0.3, 0.6) * (1 - Panic) - 0.28 * Alert + Ch * 0.5 + (O.bSqueeze ? 0.15 : 0) + GSad * 1.15 + R1 * 0.55 - One * 0.12 * B + (Shake > 0 ? std::sin(T * 34) * 0.5 : 0);
		const double EarXTo = Speed1 * 0.38 - Clamp(Accel * 0.03, -0.3, 0.3) + Ch * 0.35 + GSad * 0.35 + Clamp(-O.VY * 0.02, 0, 0.2);
		const double TailYTo = std::sin(T * (2.6 + Speed1 * 5)) * (0.1 + 0.05 * Speed1) * (1 - Alert) - O.Lean * 0.26 - O.Steer * 0.05 + Sway * 0.16 * B + (GFist + F1 + R2) * std::sin(T * 17) * 0.24 + Ch * std::sin(T * (13 + 9 * Ch)) * 0.1 + Alert * std::sin(T * 44) * 0.035;
		const double TailXTo = -0.16 - Ch * 0.26 + GSad * 0.2 + Clamp(O.VY * 0.018, -0.14, 0.12);
		const double W = Clamp(O.Speed / 7, 0, 1), Rise = Clamp(-O.VY * 0.13, -0.12, 1.7);
		const double ScarfXTo = -(0.12 + W * 1.02 + Rise) + H * 1.1 * (1 - W * 0.3) + (Accel < 0 ? Clamp(-Accel * 0.05, 0, 0.5) : 0), ScarfZTo = Clamp(-Side * 0.045, -0.5, 0.5) - O.Lean * 0.35 + Sway * 0.2 * B;
		for (int J = 0; J < N; ++J)
		{
			SquashV += (SquashK * (-0.13 * Ch - 0.42 * GFlat * (GestureT < 0.32 ? 1 : 0) - Squash) - SquashC * SquashV) * D;
			Squash = Clamp(Squash + SquashV * D, -0.55, 0.3);
			for (int I = 0; I < 2; ++I)
			{
				const double Tilt = (I ? 1 : -1) * Clamp(Side * 0.03, -0.3, 0.3);
				EarOV[I] += (EarK[I] * (EarOTo - Tilt - EarO[I]) - EarC * EarOV[I]) * D;
				EarO[I] = Clamp(EarO[I] + EarOV[I] * D, -0.36, 1.5);
				EarXV[I] += (EarK[I] * (EarXTo - EarX[I]) - EarC * EarXV[I]) * D;
				EarX[I] = Clamp(EarX[I] + EarXV[I] * D, -0.7, 1.2);
				const double G = ScarfK * (I ? 1 : 0.86);
				ScarfXV[I] += (G * (ScarfXTo - ScarfX[I]) - ScarfC * ScarfXV[I]) * D;
				ScarfX[I] += ScarfXV[I] * D;
				ScarfZV[I] += (G * (ScarfZTo - ScarfZ[I]) - ScarfC * ScarfZV[I]) * D;
				ScarfZ[I] += ScarfZV[I] * D;
				for (int Q = 0; Q < 3; ++Q) ScarfLag[I * 3 + Q] = Damp(ScarfLag[I * 3 + Q], Q ? ScarfLag[I * 3 + Q - 1] : ScarfX[I], 19, D);
			}
			TailYV += (TailK * (TailYTo - TailY) - TailC * TailYV) * D;
			TailY += TailYV * D;
			TailXV += (TailK * (TailXTo - TailX) - TailC * TailXV) * D;
			TailX += TailXV * D;
			for (int I = 0; I < 9; ++I)
			{
				ChainX[I] = Damp(ChainX[I], I ? ChainX[I - 1] : TailX, 34, D);
				ChainY[I] = Damp(ChainY[I], I ? ChainY[I - 1] : TailY, 34, D);
			}
		}
		Drop = std::max(0.0, Drop - Dt * 2.2);

		// ---------- hacia dónde mira el cuerpo ----------
		double Face = O.bBack ? LifePi : 0;
		if (QWave > 0.01 || F1 > 0) Face = O.ToCamera * 0.86;
		if ((GWave > 0.2 || GFist > 0.2 || GClap > 0.2) && O.Speed < 2) Face = O.ToCamera;
		if (GAngry > 0.2 && O.Speed < 2) Face = -O.Look;
		double Bow = 0;
		if (F2 > 0.5)
		{
			const double C = std::fmod(Finish - 1.05, Bar * 5);
			if (C < Bar * 4) Turn += LifeTau / (Bar * 2) * Dt;
			else
			{
				Turn += WrapAngle(O.ToCamera - Turn) * (1 - std::exp(-12 * Dt));
				Bow = Ramp(0, 0.25, C - Bar * 4) * (1 - Ramp(0.8, 1.05, C - Bar * 4));
			}
		}
		else Turn += WrapAngle(Face - Turn) * (1 - std::exp(-9 * Dt));

		// ---------- cuerpo ----------
		Joint& Hip = M.Joints[M.Hip];
		Joint& Body = M.Joints[M.Body];
		Joint& Head = M.Joints[M.Head];
		const double Q = Squash, Bounce = (GFist + R2) * std::fabs(std::sin(T * 9));
		Hip.Pos = {Ch > 0.9 ? std::sin(T * 70) * 0.012 : 0, Lerp(0.125 + std::fabs(std::sin(P)) * 0.034 * Walk, 0.075, H) + std::max(0.0, -Q) * -0.1, Lerp(0, 0.13, H)};
		Hip.Rot = {0, std::cos(P) * 0.16 * Walk * S * (1 - Speed1 * 0.5) + Ch * std::sin(T * (13 + 9 * Ch)) * 0.16, O.Lean * 0.35 * S + std::sin(P) * 0.085 * Walk * S * (1 - Speed1 * 0.45) + Sway * 0.13 * B * S};
		Hip.Scale = {1 - Q * 0.55, 1 + Q, 1 - Q * 0.55};
		Body.Rot = {Lerp(-0.06 - Speed1 * 0.17 - Accel * 0.016 + GSad * 0.12 + R1 * 0.1 + Bow * -0.95 + GClap * -0.1, -1.32, H), 0, O.Lean * 0.75 * S + std::sin(T * 17) * 0.13 * Danger * S + Sway * 0.1 * B * S};
		Body.Scale = {1 + H * 0.08, (1 - H * 0.05) * (1 - R1 * 0.07 * std::sin(std::min(1.0, (1 - Relief) * 2) * LifePi)), 1 - H * 0.12};
		const double Peek = Clamp(O.Look, -1.25, 1.25) * O.LookW * S * (1 - Danger);
		Head.Rot = {Lerp(0.08 + Speed1 * 0.17 + Accel * 0.012, 1.02 - Ch * 0.22, H) + GSad * 0.42 - GFist * 0.25 - R2 * 0.2 - Panic * 0.35 - One * 0.07 * B + (O.bDazed ? std::sin(T * 3) * 0.12 : 0) + std::max(0.0, -SquashV) * 0.012,
			-O.Steer * 0.3 * (1 - std::fabs(O.LookW) * 0.5) - Peek + Ch * 0.5 + (Shake > 0 ? std::sin(T * 30) * 0.6 * std::min(1.0, Shake * 3) : 0) - Danger * Sign(O.Lean) * 0.25,
			O.Lean * 0.5 * S - std::sin(P) * 0.05 * Walk * S - Sway * 0.2 * B * S + GWave * 0.22 + QWave * 0.2 - R1 * 0.16 + (O.bDazed ? std::sin(T * 2.3) * 0.25 : 0)};

		// ---------- patas, brazos, orejas y ojos ----------
		for (int I = 0; I < 2; ++I)
		{
			const double K = I ? 1 : -1, Q2 = P + (I ? LifePi : 0), Amp = Walk * (0.52 + 0.42 * Speed1);
			const double Raise = Danger * (K * O.Lean < 0 ? 1 : 0); // la pata del lado que se levanta sale hacia fuera
			double LX = Lerp(-std::sin(Q2) * Amp, 0.35, H), LZ = Lerp(K * Raise * (0.95 + std::sin(T * 19) * 0.25), K * 1.05, H);
			LX = Lerp(LX, std::sin(T * 24 + I * LifePi) * 1.05, Panic);
			if (B > 0.3 && Walk < 0.3) LZ += K * std::max(0.0, K * Sway) * 0.5 * B * S;
			Joint& Leg = M.Joints[M.Legs[I]];
			Leg.Rot = {LX, 0, LZ};
			Leg.Pos.Y = Lerp(0.03 + std::max(0.0, std::cos(Q2)) * 0.075 * Walk + Raise * 0.05, 0.02, H);

			double AX = Lerp(std::sin(Q2) * (0.3 + 0.3 * Speed1) * Walk, 0.55, H);
			double AZ = Lerp(0.95 + Clamp(-K * O.Lean * 2.4, -0.6, 1.1) + std::sin(T * 9 + I * 2) * 0.13 * std::min(1.0, std::fabs(O.Lean) * 3) + Sway * K * 0.3 * B, 0.75 + Ch * 0.12, H);
			const auto Mix = [&AX, &AZ](double X, double Z, double C) { AX = Lerp(AX, X, C); AZ = Lerp(AZ, Z, C); };
			Mix(std::cos(T * 22 + I * 2.5) * 0.7, 1.6 + std::sin(T * 22 + I * 2.5) * 1.05, Danger * S); // manotazos
			Mix(0.1, 2.65 + std::sin(T * 27 + I * 2) * 0.3, Panic);                                     // caída al vacío
			if (I) Mix(2.25, -0.3 + std::sin((1 - Relief) * LifePi * 2.2) * 0.35, R1);                       // se seca la frente
			else Mix(0, 0.25, R1);
			Mix(0, I ? 2.75 - std::fabs(std::sin(T * 9)) * 0.5 : 0.7, std::max(R2, GFist));
			Mix(0.1, I ? 2 + std::sin(T * 13) * 0.5 : 0.45, std::max(GWave, QWave));
			Mix(0.15, 0.12, GSad);
			Mix(1.3, -0.36 + std::fabs(std::sin(T * 15)) * 0.42, GClap);
			Mix(0, 1.55, GFlat);
			Mix(I ? 0.9 + std::sin(T * 21) * 0.45 : 0, I ? 2.1 : 0.5, GAngry);
			Mix(0, 2.6 + std::sin(T * 13 + I) * 0.28, F1);                                              // meta: salta, baila y hace la reverencia
			Mix(Sway * 0.3, 1.45 + Sway * K * 0.35, F2 * (1 - Bow));
			Mix(-0.5, 0.75, Bow);
			Joint& Arm = M.Joints[M.Arms[I]];
			Arm.Rot = {AX, 0, K * AZ};
			Arm.Scale = {1, 1 + (O.bFar ? 0.7 : 0.35) * std::max({Danger * S, Panic, F1, I ? std::max({GWave, GFist, R2, QWave, GAngry}) : 0.0}), 1};

			Joint& Ear = M.Joints[M.Ears[I]];
			Ear.Rot = {-0.12 + EarX[I], -K * 0.3, -K * (0.38 + EarO[I])};
			Ear.Scale = {1, 1 + Clamp(-EarO[I] * 0.35, -0.12, 0.1), 1};
			const double Wide = 1 + 0.32 * std::max({Scare > 0 ? 1.0 : 0.0, Danger, Panic, GAngry * 0.3});
			const bool bBlink = std::fmod(T * 0.31, 1) < 0.03 && Alert < 0.1;
			M.Joints[M.Eyes[I]].Scale = {Wide, O.bDazed || GFlat > 0.3 ? 0.18 : bBlink ? 0.1 : H > 0.5 && O.bSqueeze ? 0.42 - Ch * 0.24 : R1 > 0.3 || R2 > 0.3 || GFist > 0.3 || Bow > 0.3 ? 0.32 : GSad > 0.3 ? 0.6 : Wide, 1};
		}

		// ---------- boca y gotas ----------
		const double Open = Clamp(std::max({Danger, Panic, Scare > 0 ? 1.0 : 0.0, F1 * 0.8, GFist * 0.7, R2 * 0.7, O.bFlying && !O.bDazed ? 1.0 : 0.0, GAngry * (0.4 + 0.4 * std::sin(T * 16))}), 0, 1);
		Joint& Mouth = M.Joints[M.Mouth];
		Mouth.bVisible = Open > 0.08;
		Mouth.Scale = {0.6 + 0.4 * Open, std::max(0.05, Open), 1};
		const double Sweat = std::max(Danger, Panic * 0.8);
		for (int I = 0; I < 2; ++I)
		{
			const double K = I ? 1 : -1, U = std::fmod(T * 2.3 + I * 0.5, 1), E = Sweat * (1 - U * 0.6);
			Joint& Bead = M.Joints[M.Sweat[I]];
			Bead.bVisible = Sweat > 0.3;
			Bead.Pos = {K * (0.17 + U * 0.3), 0.3 + U * 0.42 - U * U * 0.62, 0.02};
			Bead.Scale = {E, E * 1.35, E};
		}

		// ---------- cola y bufanda ----------
		for (int I = 0; I < 9; ++I)
		{
			Vec3& R = M.Joints[M.Tail[I]].Rot;
			R.Y = ChainY[I];
			R.X = Lerp(I ? ChainX[I] : Lerp(0.25, 1.25, H) + ChainX[0] + 0.16, I ? -0.03 + std::sin(T * 40 + I) * 0.02 : -0.95 + H * 1.2, Alert * (1 - Panic * 0.4));
		}
		for (int J = 0; J < 2; ++J)
		{
			const double Sd = J ? 1 : -1;
			for (int I = 0; I < 4; ++I)
			{
				const double Flutter = std::sin(T * (5 + W * 9) - I * 0.9 + Sd) * (0.04 + W * 0.16);
				Vec3& R = M.Joints[M.Flap[J][I]].Rot;
				R.X = I ? Clamp((ScarfLag[J * 3 + I - 1] - (I > 1 ? ScarfLag[J * 3 + I - 2] : ScarfX[J])) * 0.9, -0.7, 0.7) - Flutter : ScarfX[J] - Flutter;
				R.Z = I ? ScarfZ[J] * 0.25 : Sd * 0.14 + ScarfZ[J];
			}
		}

		// ---------- altura sobre la rueda ----------
		Lift = Drop + Bounce * (O.bFar ? 0.34 : 0.13) + Panic * 0.16 + F1 * std::fabs(std::sin(Finish * LifePi * 3)) * 0.34 + F2 * One * 0.1 * (1 - Bow)
			+ (Scare > 0.3 && bFree ? std::sin((0.45 - std::min(0.45, Scare)) / 0.15 * LifePi) * 0.06 : 0);
		if (O.bFlying) PoseFall(M, O, Dt);
		M.Joints[M.Stars].bVisible = O.bDazed || GFlat > 0.3;
		M.Joints[M.Stars].Rot.Y = T * 3;
	}

	// La trayectoria la pone PlayerRig; aquí solo gira el cuerpo alrededor de su centro.
	void Life::PoseFall(MouseRig& M, const PoseInput& O, double Dt)
	{
		const bool bRest = O.bDazed;
		double AX = 0, AY = 0, Y = 0;
		const auto Arm = [&M](int I, double X, double Z) { M.Joints[M.Arms[I]].Rot = {X, 0, (I ? 1 : -1) * Z}; };
		const auto Leg = [&M](int I, double X, double Z) { M.Joints[M.Legs[I]].Rot = {X, 0, (I ? 1 : -1) * Z}; };
		Lift = 0;
		if (FallKind == 0)
		{
			if (!bRest) Roll -= 13 * Dt;
			else Roll = Damp(Roll, std::floor(Roll / LifeTau + 0.5) * LifeTau, 22, Dt);
			AX = Roll;
			for (int I = 0; I < 2 && !bRest; ++I) { Arm(I, 1.1, 0.2); Leg(I, 1.5, 0.15); }
		}
		else if (FallKind == 1)
		{
			Roll = Damp(Roll, bRest ? -1.5 : -1.25, bRest ? 30 : 7, Dt);
			AX = Roll;
			for (int I = 0; I < 2; ++I)
			{
				Arm(I, bRest ? 0 : std::sin(T * 24 + I * 3) * 0.4, bRest ? 2.1 : 1.9 + std::sin(T * 24 + I * 2) * 0.5);
				Leg(I, bRest ? -0.1 - std::max(0.0, std::sin(T * 16 + I * 3)) * 0.5 : std::sin(T * 22 + I * 3) * 0.5, 0.45);
			}
		}
		else if (FallKind == 2)
		{
			for (int I = 0; I < 2 && !bRest; ++I) { Arm(I, std::sin(T * 30 + I * LifePi) * 1.1, 0.5); Leg(I, std::sin(T * 34 + I * LifePi) * 1.25, 0.05); }
			AX = bRest ? 0 : -0.18;
		}
		else
		{
			if (!bRest) Roll += 16 * Dt;
			AY = bRest ? Roll * std::exp(-6 * RestT) : Roll;
			AX = 1.5 * (bRest ? 1 - std::exp(-20 * RestT) : Ramp(0.1, 0.6, FlyT) * 0.5);
			for (int I = 0; I < 2; ++I) { Arm(I, 0.2, 1.55); Leg(I, 0.6 + std::sin(T * 17 + I * LifePi) * 0.45 * (bRest ? 1 : 0.3), 0.35); }
		}
		const bool bLying = bRest && (FallKind == 1 || FallKind == 3);
		if (bRest && !bLying)
			for (int I = 0; I < 2; ++I) { Leg(I, 1.35, 0.35); Arm(I, 0.2, 0.5 + std::sin(T * 5 + I * 3) * 0.12); }
		// gira alrededor de un punto 0,22 m sobre la cadera; tumbado, ese punto baja hasta que el cuerpo toca el suelo
		constexpr double C = 0.22;
		Y = bRest && !bLying ? 0.07 + C : Lerp(0.125 + C, 0.2, bLying ? std::min(1.0, RestT / 0.06) : 0);
		M.Joints[M.Hip].Rot = {AX, AY, bRest ? 0 : std::sin(T * 18) * 0.1};
		M.Joints[M.Hip].Pos = {0, Y - C * std::cos(AX), -C * std::sin(AX)};
		M.Joints[M.Body].Rot = {-0.06, 0, bRest ? std::sin(T * 2.5) * 0.09 : 0};
	}
}
