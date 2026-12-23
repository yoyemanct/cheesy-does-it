// La cueva: la barca, los avisos de sonido y la luz de las velas. Lee lo que escribe cueva_js.cjs. Uso: cueva <barca.txt>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

#include "RCCore/RCVals.h"
using namespace rc;

int main(int, char** Args)
{
	int Bad = 0;
	std::ifstream In(Args[1]);
	double T, Worst = 0;
	int Boats = 0;
	Vec3 P;
	Quat Q;
	while (In >> T >> P.X >> P.Y >> P.Z >> Q.X >> Q.Y >> Q.Z >> Q.W)
	{
		const Pose B = Boat(T);
		const double Side = B.Rot.X * Q.X + B.Rot.Y * Q.Y + B.Rot.Z * Q.Z + B.Rot.W * Q.W;
		Worst = std::max({Worst, std::fabs(B.Pos.X - P.X), std::fabs(B.Pos.Y - P.Y), std::fabs(B.Pos.Z - P.Z), 1 - std::fabs(Side)});
		++Boats;
	}
	Bad += !Boats || Worst > 1e-9;
	std::printf("barca: %d posturas, error máximo %.1e\n", Boats, Worst);

	// Cada aviso suena una vez por vuelta y en el cuadro en que la pieza arranca, a cualquier número de cuadros por segundo
	const double Beat = 180.0 / 168.0;
	int Wrong = 0;
	for (const double Fps : {24.0, 30.0, 60.0, 144.0, 237.0})
		for (const auto& [Cycle, At] : {std::pair{6.0, 2.0}, {6.0, 5.5}, {8.0, 3.0}, {8.0, 6.7}})
		{
			int Rings = 0;
			const int Frames = static_cast<int>(600 * Fps);
			for (int I = 1; I <= Frames; ++I)
			{
				const double Now = I / Fps;
				if (!Passed((I - 1) / Fps, Now, Beat, Cycle, 0, At)) continue;
				++Rings;
				const double Late = std::fmod(Now / Beat - At + Cycle, Cycle) * Beat;
				Wrong += Late > 1 / Fps + 1e-9;
			}
			Wrong += Rings != static_cast<int>(std::floor((600 / Beat - At) / Cycle)) + 1;
		}
	Bad += Wrong > 0;
	std::printf("avisos de puerta y montacargas: %d fuera de su momento\n", Wrong);

	// La luz de las velas no da saltos al rodar junto a ellas
	const std::vector<Candle> Candles{{{-1, 6.9, -28}, 0.55}, {{1, 6.9, -31}, 0.55}, {{-1, 6.9, -34}, 0.55}};
	double Jump = 0, Before = -1, Top = 0;
	for (int I = 0; I <= 6000; ++I)
	{
		Vec3 Where;
		const double Now = CandleLight(Candles, {0, 7.2, -I * 0.01}, Where);
		if (Before >= 0) Jump = std::max(Jump, std::fabs(Now - Before));
		Before = Now;
		Top = std::max(Top, Now);
	}
	Bad += Jump > Top * 0.02 || Before != 0;
	std::printf("velas: máximo %.3f, mayor cambio por centímetro %.4f\n", Top, Jump);
	std::printf(Bad ? "MAL\n" : "bien\n");
	return Bad;
}
