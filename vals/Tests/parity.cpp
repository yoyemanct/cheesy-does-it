// Repite en C++ las partidas de gen_trace.cjs y compara el estado en cada paso.
#include "RCCore/RCRig.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
using namespace rc;

static World Load(const std::string& File)
{
	World W; std::ifstream In(File); std::string Line, K;
	while (std::getline(In, Line))
	{
		std::istringstream S(Line); S >> K; Collider C; Mover M;
		if (K == "floor") S >> W.Floor >> W.Drop;
		else if (K == "start") S >> W.Start.X >> W.Start.Y >> W.Start.Z >> W.Start.Yaw;
		else if (K == "goal") { W.Finish.bValid = true; S >> W.Finish.X >> W.Finish.Y >> W.Finish.Z >> W.Finish.R; }
		else if (K == "box") { S >> C.X0 >> C.X1 >> C.Z0 >> C.Z1 >> C.Y0 >> C.Y1 >> C.Bot >> C.bLost >> C.Mover; W.Cols.push_back(C); }
		else if (K == "cyl") { C.Shape = EShape::Cylinder; S >> C.CX >> C.CZ >> C.R >> C.Y0 >> C.Y1 >> C.Bot >> C.bLost >> C.Mover; W.Cols.push_back(C); }
		else if (K == "sph") { C.Shape = EShape::Sphere; S >> C.CX >> C.CY >> C.CZ >> C.R >> C.Mover; W.Cols.push_back(C); }
		else if (K == "slide") { S >> M.Axis >> M.Amp >> M.W; W.Movers.push_back(M); }
		else if (K == "pend") { M.Kind = EMover::Pendulum; S >> M.X >> M.Y >> M.Z >> M.L >> M.Amp >> M.W >> M.Ph; W.Movers.push_back(M); }
		else if (K == "pulley") { M.Kind = EMover::Pulley; S >> M.Range >> M.VMax >> M.Acc >> M.Wait >> M.bSack; W.Movers.push_back(M); }
		else if (K == "sink") { M.Kind = EMover::Sink; M.Axis = 1; S >> M.Amp >> M.Ph >> M.Beat >> M.Cycle >> M.Down >> M.Ramp; W.Movers.push_back(M); }
		else if (K == "bellows") { M.Kind = EMover::Bellows; M.Axis = 2; S >> M.Amp >> M.Ph >> M.Beat >> M.Open >> M.Hold >> M.Shut; W.Movers.push_back(M); }
		else if (K == "mate") { M.Kind = EMover::PulleyMate; W.Movers.push_back(M); }
		else if (K == "balloon") { M.Kind = EMover::Balloon; S >> M.Range >> M.VMax >> M.Acc >> M.Wait; W.Movers.push_back(M); }
		else if (K == "check") { Respawn R; S >> R.X >> R.Y >> R.Z >> R.Yaw >> R.R; W.Checks.push_back(R); }
		else if (K == "bit") { Bit B; S >> B.X >> B.Y >> B.Z; W.Bits.push_back(B); }
		if (!S) { std::cerr << "línea mala: " << Line << "\n"; std::exit(2); }
	}
	return W;
}

int main(int Argc, char** Argv)
{
	if (Argc < 2) return 2;
	const std::string Dir = std::string(Argv[1]) + "/";
	std::map<std::string, World> Worlds;
	const std::map<std::string, EWheel> Wheels{{"queso", EWheel::Queso}, {"chapa", EWheel::Chapa}, {"ficha", EWheel::Ficha}, {"dona", EWheel::Dona}};
	constexpr int N = 31;
	const char* Names[] = {"x", "y", "z", "yaw", "vx", "vy", "vz", "phi", "dphi", "yawR", "charge", "spin", "time", "coyote", "air"};
	double Max[15] = {};
	long Steps = 0, Exact = 0, FlagBad = 0; int Runs = 0, RunsBad = 0; std::map<int, int> Seen;
	std::ifstream List(Dir + "runs.txt"); std::string File, Level, Wheel, Name; int Easy; long Count;
	while (List >> File >> Level >> Wheel >> Easy >> Count >> Name)
	{
		std::vector<double> D(static_cast<size_t>(Count * N)); std::ifstream In(Dir + File, std::ios::binary); In.read(reinterpret_cast<char*>(D.data()), static_cast<std::streamsize>(D.size() * 8));
		if (!Worlds.count(Level)) Worlds[Level] = Load(Dir + Level + ".txt");
		World W = Worlds.at(Level); Sim S(W, Wheels.at(Wheel), Easy != 0); long First = -1; double Worst = 0;
		for (long I = 0; I < Count; ++I)
		{
			const double* R = &D[static_cast<size_t>(I * N)];
			if (I == 0) S.T = R[10];
			if (R[0] != 0) { Respawn P; P.X = R[1]; P.Y = R[2]; P.Z = R[3]; P.Yaw = R[4]; S.Spawn(P); }
			rc::Input In2; In2.bGo = R[5] != 0; In2.bBrake = R[6] != 0; In2.Steer = R[7]; In2.Bal = R[8]; In2.bJump = R[9] != 0;
			S.Events.clear(); S.Step(1.0 / 120, In2);
			const double A[] = {S.X, S.Y, S.Z, S.Yaw, S.VX, S.VY, S.VZ, S.Phi, S.DPhi, S.YawR, S.Charge, S.Spin, S.Time, S.Coyote, S.Air};
			bool bExact = true; double Err = 0;
			for (int J = 0; J < 15; ++J) { const double E = std::fabs(A[J] - R[11 + J]); if (E != 0) bExact = false; if (E > Max[J]) Max[J] = E; Err = std::max(Err, E); }
			double H = 0, Mag = 0; for (const Event& E : S.Events) { H = H * 14 + static_cast<int>(E.Type) + 1; ++Seen[static_cast<int>(E.Type)]; if (E.Type != EEvent::Bit) Mag += E.Value; }
			const int Flags = S.bGround + 2 * static_cast<int>(S.State) + 8 * S.bDone + 16 * S.bJumped + 32 * S.bCharging;
			if (Flags != R[26] || S.Falls != R[27] || S.CheckIndex != R[28] || H != R[29] || std::fabs(Mag - R[30]) > 1e-6) { ++FlagBad; if (First < 0) First = I; }
			Worst = std::max(Worst, Err); if (First < 0 && Err > 1e-6) First = I; Exact += bExact; ++Steps;
		}
		++Runs; if (First >= 0) { ++RunsBad; std::printf("  DIVERGE %s %s %s asistido=%d paso %ld/%ld peor %.3g\n", Name.c_str(), Level.c_str(), Wheel.c_str(), Easy, First, Count, Worst); }
	}
	std::printf("física: %d partidas, %ld pasos (%.1f min), idénticos bit a bit %.2f%%, partidas que divergen %d, pasos con estado/eventos distintos %ld\n", Runs, Steps, Steps / 7200.0, 100.0 * Exact / Steps, RunsBad, FlagBad);
	for (int J = 0; J < 15; ++J) std::printf("  error máx %-7s %.3g\n", Names[J], Max[J]);
	std::printf("  eventos C++:"); for (auto& [K, V] : Seen) std::printf(" %d:%d", K, V); std::printf("\n");

	if (!std::ifstream(Dir + "pose.txt")) return RunsBad ? 1 : 0; // el cielo no repite la prueba de la pose
	// pose
	std::ifstream P(Dir + "pose.txt"); std::string K, Parent; int NP; P >> K >> NP; MouseRig M; std::vector<int> Idx; int Missing = 0; double RestErr = 0;
	const MouseRig Built;
	for (int I = 0; I < NP; ++I) { Vec3 A, B; P >> K >> Parent >> A.X >> A.Y >> A.Z >> B.X >> B.Y >> B.Z; if (Parent == "-") Parent.clear(); const int F = M.Find(K); if (F < 0) { ++Missing; continue; }
		const Joint& J = Built.Joints[static_cast<size_t>(F)]; if (J.Parent != Parent) ++Missing;
		for (double E : {J.Pos.X - A.X, J.Pos.Y - A.Y, J.Pos.Z - A.Z, J.Rot.X - B.X, J.Rot.Y - B.Y, J.Rot.Z - B.Z}) RestErr = std::max(RestErr, std::fabs(E));
		M.SetRest(K, Parent, A, B); Idx.push_back(F); }
	int Frames; P >> K >> Frames; double PosErr = 0, RotErr = 0, AxisErr = 0; int VisBad = 0;
	for (int F = 0; F < Frames; ++F)
	{
		PoseInput O; double Dt, T, Turn; P >> O.Run >> O.bBack >> O.Lean >> O.VY >> O.Speed >> O.Hug >> O.bSqueeze >> O.Steer >> O.bDazed >> Dt >> T >> Turn; M.Pose(O, Dt, T); PosErr = std::max(PosErr, std::fabs(Turn - M.Turn));
		for (int I : Idx) { bool V; Vec3 A, Sc; Quat Q; P >> V >> A.X >> A.Y >> A.Z >> Sc.X >> Sc.Y >> Sc.Z >> Q.X >> Q.Y >> Q.Z >> Q.W; const Joint& J = M.Joints[static_cast<size_t>(I)]; if (V != J.bVisible) ++VisBad;
			for (double E : {A.X - J.Pos.X, A.Y - J.Pos.Y, A.Z - J.Pos.Z, Sc.X - J.Scale.X, Sc.Y - J.Scale.Y, Sc.Z - J.Scale.Z}) PosErr = std::max(PosErr, std::fabs(E));
			const Quat C = FromEuler(J.Rot); for (double E : {Q.X - C.X, Q.Y - C.Y, Q.Z - C.Z, Q.W - C.W}) RotErr = std::max(RotErr, std::fabs(E));
			// girar y pasar al motor = pasar al motor y girar
			const Vec3 Pt{0.3, -0.7, 1.1}, L = ToEngine(Rotate(C, Pt)), R = Rotate(ToEngine(C), ToEngine(Pt)); for (double E : {L.X - R.X, L.Y - R.Y, L.Z - R.Z}) AxisErr = std::max(AxisErr, std::fabs(E)); }
	}
	if (!P) ++Missing;
	std::printf("pose: %d piezas x %d cuadros, faltan %d, reposo %.3g, error pos/escala %.3g, giro %.3g, visibilidad %d, cambio de ejes %.3g\n", NP, Frames, Missing, RestErr, PosErr, RotErr, VisBad, AxisErr);
	return RunsBad || Missing || VisBad || PosErr > 1e-9 || RotErr > 1e-9 || AxisErr > 1e-9;
}
