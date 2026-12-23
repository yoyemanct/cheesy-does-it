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

	double WrapAngle(double A) { return std::atan2(std::sin(A), std::cos(A)); }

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
		// boca de susto y gotas de sudor: esferas básicas, sin malla propia ni línea en mouse.json
		Mouth = Add("mouth", "head", {0, -0.012, -0.26}); // al frente del hocico: más abajo colgaba en el aire de perfil
		Joints[Mouth].bVisible = false;
		for (int I = 0; I < 2; ++I)
		{
			Sweat[I] = Add(std::string("sweat") + Suffix[I], "head", {0, 0.3, 0.02});
			Joints[Sweat[I]].bVisible = false;
		}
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

	// ---------- jugador ----------
	void PlayerRig::BeginFly(const Sim& S)
	{
		// scene.attach(mouse): conserva la posición que tenía sobre la rueda
		const double H = Frame.MousePos.Y, C = std::cos(S.Phi) * H + Frame.LeanY, D = std::sin(S.Phi) * H;
		Frame.MousePos = {S.X + std::cos(S.Yaw) * D, S.Y + C, S.Z + std::sin(S.Yaw) * D};
		Frame.bMouseInWorld = true;
		FlyVel = {S.VX * 0.5 + std::cos(S.Yaw) * S.Side * 1.7, 2.6, S.VZ * 0.5 + std::sin(S.Yaw) * S.Side * 1.7};
		bFlying = true;
		bRest = bOnWheel = false;
	}

	void PlayerRig::OnEvent(const Event& E, const Sim& S)
	{
		switch (E.Type)
		{
		case EEvent::Jump: Mouse.Alive.Cue(ECue::Jump, E.Value); break;
		case EEvent::Land: Mouse.Alive.Cue(ECue::Land, E.Value, S.Phi); break;
		case EEvent::Bump: Mouse.Alive.Cue(ECue::Bump); break;
		case EEvent::Fall:
			Mouse.Alive.Cue(ECue::Fly, 0, 0, S.Falls + FallShift);
			BeginFly(S);
			break;
		case EEvent::Respawn:
		case EEvent::GetUp:
			Reset();
			Mouse.Alive.Cue(ECue::Back);
			break;
		default: break;
		}
	}

	void PlayerRig::Update(Sim& S, EWheel Wheel, double Dt)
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
		O.LeanV = S.DPhi;
		O.Limit = S.LeanLimit();
		O.bGround = S.bGround;
		O.bJumped = S.bJumped;
		O.Charge = S.Charge;
		O.Beat = S.T * Life::Beat;
		O.ToCamera = WrapAngle(S.Yaw - CameraYaw + Pi);
		O.bDone = S.bDone;
		O.bFar = Friend != nullptr;
		if (Friend)
		{
			const double DX = Friend->X - S.X, DZ = Friend->Z - S.Z, Near = Clamp((Hypot(DX, DZ) - 2.5) / 2.5, 0, 1);
			O.Look = WrapAngle(std::atan2(DX, -DZ) - S.Yaw);
			O.LookW = 0.75 * (1 - Near * Near * (3 - 2 * Near));
		}

		if (bFlying)
		{
			Vec3& P = F.MousePos;
			const double QX = S.X + std::cos(S.Yaw) * Radius * S.Side, QZ = S.Z + std::sin(S.Yaw) * Radius * S.Side; // centro del queso tumbado
			if (!bRest)
			{
				FlyVel.Y -= Gravity * Dt;
				P.X += FlyVel.X * Dt;
				P.Y += FlyVel.Y * Dt;
				P.Z += FlyVel.Z * Dt;
				double G = S.Support(P.X, P.Z, P.Y + 0.7);
				const bool bOver = std::fabs(S.Phi) > 1.2 && Hypot(P.X - QX, P.Z - QZ) < Radius + 0.04;
				if (bOver) G = std::max(G, S.Y + HW * 2); // cae sobre el queso, no dentro
				if (FlyVel.Y < 0 && G > -1e8 && P.Y <= G)
				{
					P.Y = G;
					bRest = true;
					F.bMouseHit = true;
					Mouse.Alive.Cue(ECue::Thud);
					bOnWheel = bOver;
					RestX = P.X - QX;
					RestZ = P.Z - QZ;
				}
			}
			if (bRest && bOnWheel) // si el queso resbala, va encima
			{
				P.X = QX + RestX;
				P.Z = QZ + RestZ;
			}
			O.Run = O.Lean = O.LeanV = O.Speed = O.Hug = O.Charge = O.Steer = 0;
			O.bBack = O.bSqueeze = O.bDone = false;
			O.VY = bRest ? 0 : FlyVel.Y;
			O.bGround = O.bDazed = bRest;
			O.bFlying = true;
			Mouse.Pose(O, Dt);
			F.MouseRotY = -S.Yaw + Pi * 0.8;
			return;
		}
		if (S.bDone) O.Run = O.Speed = O.Hug = 0;
		Mouse.Pose(O, Dt);
		F.MousePos = {0, Radius * 2 + Mouse.Alive.Lift, 0};
		F.MouseRotY = Mouse.Alive.Turn;
	}

	// ---------- cámara ----------
	void FollowCamera::UpdateMenu(const Sim& S, double T)
	{
		const double A = 0.62 + std::sin(T * 0.25) * MenuSway + MenuTurn + Drag, D = 4.5;
		Facing = A + Pi; // la cámara está delante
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
		Facing = A;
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
