// Lee los niveles en texto que deja simular.ps1
#pragma once
#include "RCCore/RCSim.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace rc;

inline World LoadWorld(const std::string& File)
{
	World W; std::ifstream In(File); std::string Line, K;
	if (!In) { std::cerr << "falta " << File << "\n"; std::exit(2); }
	while (std::getline(In, Line))
	{
		std::istringstream S(Line); if (!(S >> K)) continue; Collider C; Mover M;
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
		else if (K == "glide") { M.Kind = EMover::Glide; S >> M.X >> M.Y >> M.Z >> M.Ph >> M.Beat >> M.Cycle >> M.Start >> M.Open >> M.Hold >> M.Shut >> M.bBack; W.Movers.push_back(M); }
		else if (K == "sway") { M.Kind = EMover::Sway; S >> M.X >> M.Y >> M.Z >> M.Ph >> M.Beat >> M.Cycle >> M.Lag; W.Movers.push_back(M); }
		else if (K == "mate") { M.Kind = EMover::PulleyMate; W.Movers.push_back(M); }
		else if (K == "balloon") { M.Kind = EMover::Balloon; S >> M.Range >> M.VMax >> M.Acc >> M.Wait; W.Movers.push_back(M); }
		else if (K == "check") { Respawn R; S >> R.X >> R.Y >> R.Z >> R.Yaw >> R.R; W.Checks.push_back(R); }
		else if (K == "bit") { Bit B; S >> B.X >> B.Y >> B.Z; W.Bits.push_back(B); }
		if (!S) { std::cerr << "linea mala: " << Line << "\n"; std::exit(2); }
	}
	return W;
}

