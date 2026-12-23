#include "RCCore/RCDuelBot.h"
#include <algorithm>
#include <cmath>

namespace rc
{
	namespace Medium { constexpr double Lag = 0.24, Charge = 0.11, Distance = 0.35, Angle = 0.15; }

	void DuelBot::Rethink()
	{
		ErrCharge = Error() * Medium::Charge;
		ErrDistance = Error() * Medium::Distance;
		ErrAngle = Medium::Angle * 2;
	}

	Input DuelBot::Next(const Duel& D, double Dt)
	{
		const Sim& S = *D.Sims[static_cast<size_t>(Player)];
		if (D.Lit.empty() || !D.Free(Player))
		{
			// sin nada que buscar, vuelve hacia el centro
			Target = -1;
			Pending = Medium::Lag;
			const double L = Hypot(S.X, S.Z);
			return L > 6 ? Steering(S, -S.X / L, -S.Z / L, false) : Input();
		}
		if (Pending > 0) { Pending -= Dt; return Input(); }
		if (Target < 0 || std::find(D.Lit.begin(), D.Lit.end(), Target) == D.Lit.end())
		{
			if (Target >= 0) Pending = Medium::Lag;
			const auto Far = [&](int Index) { const Arch& A = D.Arches[static_cast<size_t>(Index)]; return Hypot(A.X - S.X, A.Z - S.Z) + A.Y * 1.6; };
			Target = *std::min_element(D.Lit.begin(), D.Lit.end(), [&](int P, int Q) { return Far(P) < Far(Q); });
			Rethink();
			return Input();
		}
		if (S.State != EState::Play) { Rethink(); return Input(); }

		const Arch& A = D.Arches[static_cast<size_t>(Target)];
		const double DX = A.X - S.X, DZ = A.Z - S.Z, Flat = Hypot(DX, DZ), Edge = Flat - A.R;
		double AX = DX, AZ = DZ;
		bool bJump = false;
		{
			// rodea la estatua del centro
			const double L = Flat > 0 ? Flat : 1, Along = Clamp((-S.X * DX + (-0.9 - S.Z) * DZ) / (L * L), 0, 1);
			const double CX = S.X + DX * Along, CZ = S.Z + DZ * Along + 0.9, Q = Hypot(CX, CZ);
			if (Q < 2 && Along > 0.02 && Along < 0.98)
			{
				const double M = std::max(Q, 0.05);
				AX += CX / M * (2.2 - Q) * 3;
				AZ += CZ / M * (2.2 - Q) * 3;
			}
		}
		if (A.R > 0 && S.Y < A.Y - 0.3)
		{
			const double VY = std::sqrt(34 * (A.Y + 0.4)), Need = Clamp((VY - 3.9) / 5.1 + ErrCharge, 0.05, 1);
			const double Rise = (VY - std::sqrt(std::max(0.0, VY * VY - 34 * (A.Y - 0.2)))) / 17;
			const double Release = std::max(0.75, std::max(1.0, S.V) * Rise + 0.6 + ErrDistance);
			if (S.bGround)
			{
				if (Back > 0)
				{
					Back -= Dt;
					const double L = Flat > 0 ? Flat : 1;
					return Steering(S, -DX / L - S.X * 0.05, -DZ / L - S.Z * 0.05, false);
				}
				if (S.bCharging) bJump = !((S.Charge >= Need && Edge < Release + 0.05) || (Edge < 0.5 && S.Charge >= Need));
				else
				{
					const double Turn = std::atan2(DX, -DZ) - S.Yaw, Off = std::fabs(std::atan2(std::sin(Turn), std::cos(Turn)));
					if (Edge < std::max(1.4, S.V) * 0.85 * Need + Release && Off < 0.5 && S.V > 1.5) bJump = true;
					if (Edge < 0.9 && S.V < 1.2)
					{
						Back = 0.9 + Random() * 0.5;
						Rethink();
					}
				}
			}
		}
		else Back = 0;

		const double L0 = Hypot(AX, AZ), L = L0 > 0 ? L0 : 1, W = ErrAngle * std::sin(D.T * 1.3 + Player * 2), X = AX / L, Z = AZ / L;
		return Steering(S, X * std::cos(W) - Z * std::sin(W), X * std::sin(W) + Z * std::cos(W), bJump);
	}
}