#include "RCCore/RCWatch.h"

#if !defined(RC_PRUEBAS) || RC_PRUEBAS
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace rc
{
	void Watch::Note(const char* What, const Sim& S, double Value)
	{
		if (!First.empty()) return;
		char Text[256];
		std::snprintf(Text, sizeof(Text), "%s %.2f en t=%.2f pos=(%.2f %.2f %.2f) estado=%d suelo=%d apoyo=%d", What, Value, S.T, S.X, S.Y, S.Z, static_cast<int>(S.State), S.bGround ? 1 : 0, S.On);
		First = Text;
	}

	void Watch::Pose(Sim& S)
	{
		++Steps;
		if (S.State == EState::Void) return;
		if (S.bGround)
		{
			// el mismo margen con el que RCSim decide que sigue rodando y no cayendo
			const double Gap = S.Y - S.Support(S.X, S.Z, S.Y + StepHeight), Allowed = 0.1 + Hypot(S.VX, S.VZ) * FixedDt * 1.3;
			// la llanta puede rozar un canto al caer y soltarlo enseguida: eso dura un paso y no se ve
			Loose = Gap > Allowed ? Loose + 1 : 0;
			if (Loose > 2)
			{
				++Floating;
				WorstGap = std::max(WorstGap, std::min(Gap, 99.0));
				Note("flota", S, std::min(Gap, 99.0));
			}
		}
		else Loose = 0;
		if (S.Y < S.W->Floor - 1) { ++Sunk; Note("hundido", S, S.Y); }
		if (S.State != EState::Play) return;
		double Graze = 0;
		for (const Collider& C : S.W->Cols)
		{
			double Depth = 0;
			if (C.Shape == EShape::Sphere)
			{
				const double DY = C.CY - (S.Y + 0.8);
				if (std::fabs(DY) < 0.7) Depth = C.R - Hypot(S.X - C.CX, S.Z - C.CZ);
			}
			else
			{
				if (C.Bot > S.Y + 1.4) continue;
				double Height = C.Y0;
				if (C.Shape == EShape::Box)
				{
					Depth = std::min({S.X - C.X0, C.X1 - S.X, S.Z - C.Z0, C.Z1 - S.Z});
					Height = Lerp(C.Y0, C.Y1, Clamp((C.Z1 - S.Z) / (C.Z1 - C.Z0), 0, 1));
				}
				else Depth = C.R - Hypot(S.X - C.CX, S.Z - C.CZ);
				if (Height <= S.Y + StepHeight + 0.02) continue;
			}
			if (Depth <= 0.05) continue;
			// al caer por una rendija más angosta que él, como la del funicular del puerto, roza uno de los lados un par de pasos
			if (!S.bGround && S.VY < 0 && Depth <= 0.1 && Wedged < 2) { Graze = Depth; continue; }
			++Inside;
			WorstDepth = std::max(WorstDepth, Depth);
			Note("dentro de un solido", S, Depth);
		}
		Wedged = Graze > 0 ? Wedged + 1 : 0;
	}

	void Watch::Step(Sim& S, size_t FirstEvent, bool bPushed)
	{
		Pose(S);
		bool bReset = bPushed;
		for (size_t I = FirstEvent; I < S.Events.size(); ++I)
		{
			const EEvent E = S.Events[I].Type;
			bReset = bReset || E == EEvent::Jump || E == EEvent::Launch || E == EEvent::Respawn || E == EEvent::GetUp;
		}
		if (S.bGround || S.State == EState::Void) { bAir = false; return; }
		if (!bAir || bReset)
		{
			// lo más alto que puede llegar con la velocidad con que salió (salto, rampa o golpe)
			bAir = true;
			Top = S.Y + std::max(0.5, S.VY > 0 ? S.VY * S.VY / (2 * Gravity) + 0.1 : 0.0);
		}
		else if (S.VY > LastVY + 1e-6) { ++Rising; Note("sube sin motivo", S, S.VY - LastVY); }
		LastVY = S.VY;
		if (S.Y > Top) { ++Rising; Note("mas alto que su salto", S, S.Y - Top); }
	}

	void Watch::Drawn(const Sim& S, double X, double Y, double Z)
	{
		const double Gap = Hypot(Hypot(X - S.X, Z - S.Z), Y - S.Y);
		WorstApart = std::max(WorstApart, Gap);
		if (Gap > 0.05) { ++Apart; Note("dibujo lejos de la fisica", S, Gap); }
	}

	void Watch::Movers(const World& W, double Dt)
	{
		const bool bKnown = Last.size() == W.Movers.size();
		Last.resize(W.Movers.size());
		for (size_t I = 0; I < W.Movers.size(); ++I)
		{
			const Mover& M = W.Movers[I];
			const double Step = std::fabs(M.Pos - Last[I]);
			if (bKnown && (M.Kind == EMover::Pulley || M.Kind == EMover::Balloon) && Step > M.VMax * (W.bTimetable ? 1.3 : 1.0) * Dt * 1.01 + 1e-9)
			{
				++Fast;
				if (First.empty()) First = "pieza movil " + std::to_string(I) + " va a " + std::to_string(Step / Dt) + " m/s y su maximo es " + std::to_string(M.VMax);
			}
			Last[I] = M.Pos;
		}
	}

	std::string Watch::Report() const
	{
		char Text[512];
		std::snprintf(Text, sizeof(Text), "fallos=%ld de %ld (flota=%ld dentro=%ld sube=%ld hundido=%ld dibujo=%ld pieza=%ld) hueco=%.2f m, dibujo-fisica=%.4f m%s%s",
			Bad(), Steps, Floating, Inside, Rising, Sunk, Apart, Fast, WorstGap, WorstApart, First.empty() ? "" : " | primero: ", First.c_str());
		return Text;
	}
}
#endif