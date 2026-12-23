// Compara el dibujo del ratón en C++ con el del prototipo. Uso: paridad_vida <traza>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include "RCCore/RCRig.h"
using namespace rc;
int main(int, char** Args)
{
	std::ifstream In(Args[1]); std::string Line; double Worst = 0; long Values = 0, Frames = 0, Bad = 0, Games = 0, Falls = 0, Finished = 0; std::string Where;
	World W; std::unique_ptr<Sim> S, Pal; PlayerRig Rig; long F = 0;
	std::vector<int> Order;
	while (std::getline(In, Line))
	{
		std::istringstream L(Line); std::string K; L >> K;
		if (K == "P")
		{
			int Easy, Friend; L >> Easy >> Friend; W = World(); W.Floor = -20;
			const auto Box = [](double X0, double X1, double F0, double F1, double Y) { Collider C; C.X0 = X0; C.X1 = X1; C.Z0 = -F1; C.Z1 = -F0; C.Y0 = C.Y1 = Y; C.Bot = Y - 1; return C; };
			W.Cols = {Box(-14, 14, -14, 30, 0), Box(-9, 9, 30, 36, 0.9), Box(-14, 14, 38, 90, 0.9)};
			W.Finish = {true, 0, 0.9, -60, 3};
			S = std::make_unique<Sim>(W, EWheel::Queso, Easy); Pal = std::make_unique<Sim>(W, EWheel::Queso, true); Pal->X = 3; Pal->Z = -5; S->Events.clear();
			Rig = PlayerRig(); Rig.Reset(); Rig.Friend = Friend ? Pal.get() : nullptr; F = 0; ++Games;
			const MouseRig& M = Rig.Mouse; Order = {M.Hip, M.Body, M.Head, M.Stars, M.Mouth, M.Sweat[0], M.Sweat[1], M.Ears[0], M.Ears[1], M.Eyes[0], M.Eyes[1], M.Arms[0], M.Arms[1], M.Legs[0], M.Legs[1]};
			for (int T : M.Tail) Order.push_back(T);
			for (auto& C : M.Flap) for (int T : C) Order.push_back(T);
		}
		else if (K == "I")
		{
			double Dt; int Steps, Go, Brake, Jump, G, Jumped; Input I; L >> Dt >> Steps >> Go >> Brake >> I.Steer >> I.Bal >> Jump >> G >> Jumped; I.bGo = Go; I.bBrake = Brake; I.bJump = Jump;
			if (Jumped) { S->Spawn(Respawn{0, 0.9, -52, 0, 3.2}); Rig.Reset(); }
			if (G) Rig.Gesture(static_cast<EGesture>(G), 1.1);
			while (Steps--) S->Step(FixedDt, I);
			for (const Event& E : S->Events) Rig.OnEvent(E, *S);
			S->Events.clear(); Rig.CameraYaw = std::sin(F * 0.01); Rig.Update(*S, EWheel::Queso, Dt);
		}
		else if (K == "O")
		{
			std::vector<double> Mine{Rig.Frame.MousePos.X, Rig.Frame.MousePos.Y, Rig.Frame.MousePos.Z, Rig.Frame.MouseRotY, Rig.Mouse.Alive.Lift};
			for (int J : Order) { const Joint& Q = Rig.Mouse.Joints[J]; for (const Vec3& V : {Q.Pos, Q.Rot, Q.Scale}) { Mine.push_back(V.X); Mine.push_back(V.Y); Mine.push_back(V.Z); } Mine.push_back(Q.bVisible); }
			for (size_t N = 0; N < Mine.size(); ++N) { double V; if (!(L >> V)) { std::cout << "faltan datos\n"; return 2; } const double E = std::fabs(V - Mine[N]); ++Values; if (!(E < 1e-6)) { if (!Bad++) Where = "partida " + std::to_string(Games) + " cuadro " + std::to_string(F) + " valor " + std::to_string(N) + ": " + std::to_string(V) + " / " + std::to_string(Mine[N]); } Worst = std::max(Worst, E); }
			++F; ++Frames;
		}
		else if (K == "E") { int A, B; L >> A >> B; Falls += A; Finished += B; if (S->Falls != A || S->bDone != (B != 0)) { std::cout << "la partida no termina igual\n"; return 1; } }
	}
	std::cout << Games << " partidas, " << Frames << " cuadros, " << Values << " valores, " << Falls << " caídas, " << Finished << " metas; mayor diferencia " << Worst << ", distintos " << Bad << " " << Where << "\n";
	return Bad || !Frames;
}
