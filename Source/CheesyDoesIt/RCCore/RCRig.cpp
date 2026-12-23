#include "RCCore/RCRig.h"

#include <algorithm>
#include <cmath>

namespace rc
{
	static constexpr double Pi = 3.141592653589793;

	Quat FromEuler(const Vec3& R)
	{
		const double C1 = std::cos(R.X / 2), C2 = std::cos(R.Y / 2), C3 = std::cos(R.Z / 2);
		const double S1 = std::sin(R.X / 2), S2 = std::sin(R.Y / 2), S3 = std::sin(R.Z / 2);
		return {S1 * C2 * C3 + C1 * S2 * S3, C1 * S2 * C3 - S1 * C2 * S3, C1 * C2 * S3 + S1 * S2 * C3, C1 * C2 * C3 - S1 * S2 * S3};
	}

	Quat Mul(const Quat& A, const Quat& B)
	{
		return {A.X * B.W + A.W * B.X + A.Y * B.Z - A.Z * B.Y,
			A.Y * B.W + A.W * B.Y + A.Z * B.X - A.X * B.Z,
			A.Z * B.W + A.W * B.Z + A.X * B.Y - A.Y * B.X,
			A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z};
	}

	Vec3 Rotate(const Quat& Q, const Vec3& P)
	{
		const double TX = 2 * (Q.Y * P.Z - Q.Z * P.Y), TY = 2 * (Q.Z * P.X - Q.X * P.Z), TZ = 2 * (Q.X * P.Y - Q.Y * P.X);
		return {P.X + Q.W * TX + Q.Y * TZ - Q.Z * TY, P.Y + Q.W * TY + Q.Z * TX - Q.X * TZ, P.Z + Q.W * TZ + Q.X * TY - Q.Y * TX};
	}

	// ---------- ratón ----------
	int MouseRig::Add(const std::string& Name, const std::string& Parent, const Vec3& Pos, const Vec3& Rot)
	{
		Joint J;
		J.Name = Name;
		J.Parent = Parent;
		J.Pos = Pos;
		J.Rot = Rot;
		Joints.push_back(J);
		return static_cast<int>(Joints.size()) - 1;
	}

	MouseRig::MouseRig()
	{
		Hip = Add("hip", "", {0, 0.125, 0});
		Body = Add("body", "hip", {0, 0, 0});
		Head = Add("head", "body", {0, 0.41, -0.02});
		const char* Suffix[2] = {"L", "R"};
		for (int I = 0; I < 2; ++I)
		{
			const double S = I ? 1 : -1;
			Ears[I] = Add(std::string("ear") + Suffix[I], "head", {S * 0.185, 0.235, 0.03}, {-0.12, -S * 0.3, -S * 0.38});
			Eyes[I] = Add(std::string("eye") + Suffix[I], "head", {S * 0.105, 0.125, -0.165}, {0, -S * 0.42, 0});
			Arms[I] = Add(std::string("arm") + Suffix[I], "body", {S * 0.165, 0.255, -0.02});
			Legs[I] = Add(std::string("leg") + Suffix[I], "hip", {S * 0.1, 0.03, 0});
			for (int J = 0; J < 4; ++J)
			{
				const std::string Base = "scarf" + std::to_string(I) + "_";
				Flap[I][J] = Add(Base + std::to_string(J), J ? Base + std::to_string(J - 1) : std::string("body"),
					J ? Vec3{0, -0.072, 0} : Vec3{S * 0.045 + 0.02, 0.3, 0.16});
			}
		}
		for (int I = 0; I < 9; ++I)
			Tail[I] = Add("tail" + std::to_string(I), I ? "tail" + std::to_string(I - 1) : std::string("body"),
				I ? Vec3{0, 0, 0.068} : Vec3{0, 0.06, 0.17});
		Stars = Add("stars", "head", {0, 0.4, 0});
		Joints[Stars].bVisible = false;
	}

	int MouseRig::Find(const std::string& Name) const
	{
		for (size_t I = 0; I < Joints.size(); ++I)
			if (Joints[I].Name == Name) return static_cast<int>(I);
		return -1;
	}

	void MouseRig::SetRest(const std::string& Name, const std::string& Parent, const Vec3& Pos, const Vec3& Rot)
	{
		const int I = Find(Name);
		if (I < 0) return;
		Joints[I].Parent = Parent;
		Joints[I].Pos = Pos;
		Joints[I].Rot = Rot;
	}

	void MouseRig::Pose(const PoseInput& O, double Dt, double T)
	{
		Hug = Damp(Hug, O.Hug, 14, Dt);
		const double H = Hug, S = 1 - H, Run = Clamp(std::fabs(O.Run) / 5, 0, 1);
		Phase += O.Run * Dt * 3.1;
		const double P = Phase;
		Turn = Damp(Turn, O.bBack ? Pi : 0, 9, Dt);

		Joint& JHip = Joints[Hip];
		Joint& JBody = Joints[Body];
		Joint& JHead = Joints[Head];
		JHip.Pos.Y = Lerp(0.125 + std::fabs(std::sin(P)) * 0.025 * Run, 0.075, H);
		JHip.Pos.Z = Lerp(0, 0.13, H);
		JBody.Rot.X = Lerp(-0.06 - Run * 0.1, -1.32, H);
		JBody.Rot.Z = O.Lean * 0.75 * S;
		JHip.Rot.Z = O.Lean * 0.35 * S;
		JBody.Scale = {1 + H * 0.08, 1 - H * 0.05, 1 - H * 0.12};
		JHead.Rot.X = Lerp(0.08 + Run * 0.06, 1.02, H) + (O.bDazed ? std::sin(T * 3) * 0.12 : 0);
		JHead.Rot.Z = O.Lean * 0.5 * S + (O.bDazed ? std::sin(T * 2.3) * 0.25 : 0);
		JHead.Rot.Y = -O.Steer * 0.3;
		for (int I = 0; I < 2; ++I)
		{
			const double K = I ? 1 : -1, Q = P + (I ? Pi : 0);
			Joints[Legs[I]].Rot = {Lerp(-std::sin(Q) * 0.75 * Run, 0.35, H), 0, Lerp(0, K * 1.05, H)};
			Joints[Legs[I]].Pos.Y = Lerp(0.03 + std::max(0.0, std::cos(Q)) * 0.05 * Run, 0.02, H);
			const double Up = 0.95 + Clamp(-K * O.Lean * 2.4, -0.6, 1.1) + std::sin(T * 9 + I * 2) * 0.13 * std::min(1.0, std::fabs(O.Lean) * 3);
			Joints[Arms[I]].Rot = {Lerp(std::sin(Q) * 0.35 * Run, 0.55, H), 0, Lerp(K * Up, K * 0.75, H)};
			Joints[Ears[I]].Rot.X = -0.12 + Clamp(O.VY * -0.05, -0.4, 0.5) + std::sin(P * 2) * 0.05 * Run;
			Joints[Eyes[I]].Scale.Y = O.bDazed ? 0.18 : std::fmod(T * 0.31, 1.0) < 0.03 ? 0.1 : H > 0.5 && O.bSqueeze ? 0.45 : 1;
		}
		for (int I = 0; I < 9; ++I)
		{
			Joints[Tail[I]].Rot.Y = std::sin(T * 3.2 - I * 0.55) * 0.13 - O.Lean * 0.12;
			Joints[Tail[I]].Rot.X = (I == 0 ? Lerp(0.25, 1.25, H) : -0.16) - Clamp(O.VY * 0.02, -0.12, 0.12);
		}
		const double W = Clamp(O.Speed / 7, 0, 1);
		for (int N = 0; N < 2; ++N)
		{
			const double Sd = N ? 1 : -1;
			for (int I = 0; I < 4; ++I)
			{
				Vec3& R = Joints[Flap[N][I]].Rot;
				R.X = (I ? 0 : -Lerp(0.12, 1.15, W)) - std::sin(T * (5 + W * 9) - I * 0.9 + Sd) * (0.05 + W * 0.2) + (I ? 0 : H * 1.1);
				R.Z = I ? 0 : Sd * 0.14;
			}
		}
		Joints[Stars].bVisible = O.bDazed;
		Joints[Stars].Rot.Y = T * 3;
	}

	// ---------- jugador ----------
	void PlayerRig::BeginFly(const Sim& S)
	{
		// scene.attach(mouse): conserva la posición que tenía sobre la rueda
		const double H = Frame.MousePos.Y, C = std::cos(S.Phi) * H + Frame.LeanY, D = std::sin(S.Phi) * H;
		Frame.MousePos = {S.X + std::cos(S.Yaw) * D, S.Y + C, S.Z + std::sin(S.Yaw) * D};
		Frame.bMouseInWorld = true;
		FlyVel = {S.VX * 0.5 + std::cos(S.Yaw) * S.Side * 1.7, 2.6, S.VZ * 0.5 + std::sin(S.Yaw) * S.Side * 1.7};
		bFlying = true;
		bRest = false;
	}

	void PlayerRig::Update(Sim& S, EWheel Wheel, double Dt, double T)
	{
		RigFrame& F = Frame;
		F.bMouseHit = false;
		F.Pos = {S.X, S.Y, S.Z};
		F.RotY = -S.Yaw;
		F.LeanZ = -S.Phi;
		const double HW = Wheel == EWheel::Dona ? 0.2 : Wheel == EWheel::Queso ? 0.19 : 0.15;
		F.LeanY = HW * std::sin(std::min(std::fabs(S.Phi), 1.5708));
		F.WheelRotX = -S.Spin;
		F.WheelScaleX = 1 + (S.bCharging ? S.Charge * 0.07 : 0) * 0.8;

		PoseInput O;
		O.Run = S.V;
		O.bBack = S.V < -0.35;
		O.Lean = S.Phi;
		O.VY = S.bGround ? 0 : S.VY;
		O.Speed = Hypot(S.VX, S.VZ);
		O.Hug = S.bCharging || (S.bJumped && !S.bGround) ? 1 : S.Air > 0.25 ? 0.6 : 0;
		O.bSqueeze = S.bCharging;
		O.Steer = S.YawR;

		if (bFlying)
		{
			Vec3& P = F.MousePos;
			if (!bRest)
			{
				FlyVel.Y -= Gravity * Dt;
				P.X += FlyVel.X * Dt;
				P.Y += FlyVel.Y * Dt;
				P.Z += FlyVel.Z * Dt;
				const double G = S.Support(P.X, P.Z, P.Y + 0.7);
				if (FlyVel.Y < 0 && G > -1e8 && P.Y <= G)
				{
					P.Y = G;
					bRest = true;
					F.bMouseHit = true;
				}
			}
			O.Run = bRest ? 0 : 6;
			O.bBack = false;
			O.Lean = bRest ? std::sin(T * 2.5) * 0.12 : std::sin(T * 18) * 0.4;
			O.VY = bRest ? 0 : FlyVel.Y;
			O.Speed = 0;
			O.Hug = 0;
			O.bDazed = bRest;
			O.Steer = 0;
			Mouse.Pose(O, Dt, T);
			F.MouseRotY = -S.Yaw + Pi * 0.8;
			if (bRest)
			{
				Mouse.Joints[Mouse.Hip].Pos.Y = 0.07;
				for (int I = 0; I < 2; ++I) Mouse.Joints[Mouse.Legs[I]].Rot = {1.35, 0, (I ? 1 : -1) * 0.35};
			}
			return;
		}
		if (S.bDone)
		{
			O.Run = 0;
			F.MousePos = {0, Radius * 2 + std::fabs(std::sin(T * 6)) * 0.16, 0};
			Mouse.Pose(O, Dt, T);
			F.MouseRotY = Mouse.Turn;
			for (int I = 0; I < 2; ++I) Mouse.Joints[Mouse.Arms[I]].Rot = {0, 0, (I ? 1 : -1) * (2.6 + std::sin(T * 12) * 0.25)};
			return;
		}
		F.MousePos = {0, Radius * 2, 0};
		Mouse.Pose(O, Dt, T);
		F.MouseRotY = Mouse.Turn;
	}

	// ---------- cámara ----------
	void FollowCamera::UpdateMenu(const Sim& S, double T)
	{
		const double A = 0.62 + std::sin(T * 0.25) * MenuSway + MenuTurn + Drag, D = 4.5;
		View.Pos = {S.X + std::sin(A) * D, S.Y + 1.55, S.Z - std::cos(A) * D};
		View.Look = {S.X, S.Y + 1.02, S.Z};
		View.FovY = 36;
	}

	void FollowCamera::Update(const Sim& S, double Dt, double T, double ConfTime)
	{
		static const double Dist[3][3] = {{4.5, 2.55, 1.25}, {6.6, 3.7, 1.1}, {3.1, 1.9, 1.35}};
		const double* D = Dist[Distance];
		Yaw += (S.Yaw - Yaw) * (1 - std::exp(-3.6 * Dt));
		if (!S.bDone && std::fabs(S.V) > 0.5) Drag = Damp(Drag, 0, 1.4, Dt);
		const double Orbit = S.bDone ? std::min(2.6, (ConfTime > 0 ? 2.2 - ConfTime : 2.2) * 1.2) : 0;
		const double A = Yaw + Drag + Orbit;
		const Vec3 Want{S.X - std::sin(A) * D[0], S.Y + D[1], S.Z + std::cos(A) * D[0]};
		const Vec3 Look{S.X + std::sin(A) * 1.1, S.Y + D[2], S.Z - std::cos(A) * 1.1};
		if (S.State == EState::Void && bHas)
		{
			View.Look = Look;
			return;
		}
		if (!bHas)
		{
			P = Want;
			L = Look;
			bHas = true;
		}
		P = {Want.X, Damp(P.Y, Want.Y, S.bGround ? 7 : 3.6, Dt), Want.Z};
		L = {Look.X, Damp(L.Y, Look.Y, S.bGround ? 8 : 5, Dt), Look.Z};
		View.Pos = P;
		View.Look = L;
		if (Shake > 0.002)
		{
			View.Pos.Y += std::sin(T * 70) * Shake;
			Shake *= std::exp(-9 * Dt);
		}
		View.FovY = Damp(View.FovY, 54 + Clamp(std::fabs(S.V) - 4, 0, 5) * 1.6, 4, Dt);
	}
}
