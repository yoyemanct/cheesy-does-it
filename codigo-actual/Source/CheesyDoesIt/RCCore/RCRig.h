// Pose del ratón, montaje rueda + ratón y cámara. Traducción de poseMouse() (p2.js)
// y de pose() y camera() (p5.js). C++ puro, metros y ejes originales, como RCSim.
#pragma once

#include "RCCore/RCLife.h"
#include "RCCore/RCSim.h"

namespace rc
{
	struct Vec3 { double X = 0, Y = 0, Z = 0; };
	struct Quat { double X = 0, Y = 0, Z = 0, W = 1; };

	Quat FromEuler(const Vec3& R);                    // Euler XYZ de three.js
	Quat Mul(const Quat& A, const Quat& B);
	Vec3 Rotate(const Quat& Q, const Vec3& P);
	double WrapAngle(double A);                       // a (-pi, pi]

	// Ejes del motor: X = -z, Y = x, Z = y. Las posiciones siguen en metros.
	inline Vec3 ToEngine(const Vec3& P) { return {-P.Z, P.X, P.Y}; }
	inline Vec3 ScaleToEngine(const Vec3& S) { return {S.Z, S.X, S.Y}; }
	inline Quat ToEngine(const Quat& Q) { return {Q.Z, -Q.X, -Q.Y, Q.W}; }

	struct Joint
	{
		std::string Name, Parent;
		Vec3 Pos, Rot, Scale{1, 1, 1};
		bool bVisible = true;
	};

	struct PoseInput
	{
		double Run = 0, Lean = 0, VY = 0, Speed = 0, Hug = 0, Steer = 0;
		bool bBack = false, bSqueeze = false, bDazed = false;
		double LeanV = 0, Limit = 1.02;               // velocidad de la inclinación y ángulo en que se cae
		double Charge = 0, Beat = 0;                  // carga del salto; pulsos del vals según la hora de la simulación
		double ToCamera = 0;                          // giro para quedar de cara a la cámara
		double Look = 0, LookW = 0;                   // hacia dónde está el amigo más cercano, y cuánto mirarlo
		bool bGround = true, bJumped = false, bFlying = false, bDone = false;
		bool bFar = false;                            // cámara fija y lejana: gestos más grandes
	};

	class MouseRig
	{
	public:
		MouseRig();                                   // reposo del prototipo
		void SetRest(const std::string& Name, const std::string& Parent, const Vec3& Pos, const Vec3& Rot);
		void Pose(const PoseInput& O, double Dt) { Alive.Pose(*this, O, Dt); }
		int Find(const std::string& Name) const;

		std::vector<Joint> Joints;
		Life Alive;

		// Articulaciones que mueve la pose (índices de Joints)
		int Hip = -1, Body = -1, Head = -1, Stars = -1, Mouth = -1;
		int Ears[2], Eyes[2], Arms[2], Legs[2], Tail[9], Flap[2][4], Sweat[2];

	private:
		int Add(const std::string& Name, const std::string& Parent, const Vec3& Pos, const Vec3& Rot = Vec3());
	};

	// Todo lo que hay que dibujar del jugador en un cuadro
	struct RigFrame
	{
		Vec3 Pos;                 // raíz
		double RotY = 0;          // giro de la raíz (Y original)
		double LeanY = 0;         // altura del grupo inclinado
		double LeanZ = 0;         // su giro en Z
		double WheelRotX = 0, WheelScaleX = 1;
		bool bMouseInWorld = false; // si va volando, posición y giro son del mundo
		Vec3 MousePos{0, Radius * 2, 0};
		double MouseRotY = 0;
		bool bMouseHit = false;   // el ratón acaba de tocar el suelo
	};

	class PlayerRig
	{
	public:
		void Reset() { bFlying = false; Frame.bMouseInWorld = false; Frame.MousePos = {0, Radius * 2, 0}; Mouse.Alive.Turn = 0; }
		void OnEvent(const Event& E, const Sim& S);   // llamar con cada evento de la física; incluye BeginFly y Reset
		void Gesture(EGesture What, double Seconds) { Mouse.Alive.Cue(ECue::Gesture, Seconds, 0, static_cast<int>(What)); }
		void BeginFly(const Sim& S);
		void Update(Sim& S, EWheel Wheel, double Dt);

		MouseRig Mouse;
		RigFrame Frame;
		double CameraYaw = 0;                         // hacia dónde mira la cámara que lo ve
		const Sim* Friend = nullptr;                  // el amigo más cercano, o nulo si juega solo
		int FallShift = 0;                            // para que dos amigos no caigan igual

	private:
		bool bFlying = false, bRest = false, bOnWheel = false;
		double RestX = 0, RestZ = 0;                  // sitio sobre el queso tumbado
		Vec3 FlyVel;
	};

	struct CameraView { Vec3 Pos, Look; double FovY = 54; };

	class FollowCamera
	{
	public:
		void Reset(double InYaw) { Yaw = InYaw; bHas = false; }
		void NextDistance() { Distance = (Distance + 1) % 3; }
		// ConfTime = segundos que quedan de confeti tras la meta
		void Update(const Sim& S, double Dt, double T, double ConfTime);
		void UpdateMenu(const Sim& S, double T);

		CameraView View;
		double Yaw = 0, Drag = 0, Shake = 0;
		double Facing = 0;                            // rumbo real de la vista, con el arrastre y la vuelta de la meta
		int Distance = 0;
		double MenuTurn = 0, MenuSway = 0.28; // INTERFAZ: hacia dónde mira la cámara del menú y cuánto se mece

	private:
		bool bHas = false;
		Vec3 P, L;
	};
}
