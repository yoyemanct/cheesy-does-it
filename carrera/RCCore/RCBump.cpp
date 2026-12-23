#include "RCCore/RCBump.h"

#include <algorithm>
#include <cmath>

namespace rc
{
	void Bumper::Contact(const std::vector<Sim*>& Sims, double R, const std::function<double()>& Random, const std::function<void(bool, size_t, size_t, double)>& Tell)
	{
		for (size_t I = 0; I < Sims.size(); ++I)
			for (size_t J = I + 1; J < Sims.size(); ++J)
			{
				Sim &A = *Sims[I], &B = *Sims[J];
				if (A.State == EState::Void || B.State == EState::Void) continue;
				double DX = B.X - A.X, DZ = B.Z - A.Z, D = Hypot(DX, DZ);
				const double DY = B.Y - A.Y;
				if (D >= R * 2 || std::fabs(DY) > 1.7) continue;
				if (D < 1e-4) { DX = 1; DZ = 0; D = 1; }
				if (std::fabs(DY) > 0.9)
				{
					// uno cae encima del otro: rebota y lo tumba
					const bool bTopIsB = DY > 0;
					Sim &Top = bTopIsB ? B : A, &Under = bTopIsB ? A : B;
					if (Top.VY < -1 && Top.State == EState::Play)
					{
						Top.VY = 6.2;
						Top.Y = std::max(Top.Y, std::min(Under.Y + 1.75, Top.Y + 0.1)); // sube de a poco: de golpe se veía como un salto en el aire
						Top.bGround = false;
						Top.bJumped = true;
						if (Under.State == EState::Play && Under.Grace <= 0)
						{
							Under.DPhi += (Random() < 0.5 ? -1 : 1) * 7;
							Under.Phi += Sign(Under.DPhi) * 0.3;
						}
						Tell(true, bTopIsB ? J : I, bTopIsB ? I : J, 0);
					}
					continue;
				}
				const double NX = DX / D, NZ = DZ / D, Pen = std::min((R * 2 - D) / 2, 0.06);
				A.X += -NX * Pen; A.Z += -NZ * Pen;
				B.X += NX * Pen; B.Z += NZ * Pen;
				A.Walls(); B.Walls(); // el empujón no puede dejar a nadie dentro de una pared
				const double VN = (A.VX - B.VX) * NX + (A.VZ - B.VZ) * NZ;
				if (VN <= 0) continue;
				const double Kick = VN * 0.85;
				A.VX -= NX * Kick; A.VZ -= NZ * Kick;
				B.VX += NX * Kick; B.VZ += NZ * Kick;
				if (VN <= 1.6) continue;
				// quien llegaba más rápido desequilibra más al otro
				const double FromA = A.VX * NX + A.VZ * NZ + Kick, FromB = -(B.VX * NX + B.VZ * NZ - Kick);
				const auto Unbalance = [](Sim& Q, double SX, double SZ, double M)
				{
					if (Q.State != EState::Play || Q.Grace > 0) return;
					const double Lateral = SX * std::cos(Q.Yaw) + SZ * std::sin(Q.Yaw);
					Q.DPhi += (Lateral >= 0 ? 1 : -1) * (0.35 + 0.65 * std::fabs(Lateral)) * M;
				};
				Unbalance(B, NX, NZ, std::min(5.2, std::max(0.3, FromA) * 0.75));
				Unbalance(A, -NX, -NZ, std::min(5.2, std::max(0.3, FromB) * 0.75));
				Tell(false, I, J, VN);
			}
	}
}
