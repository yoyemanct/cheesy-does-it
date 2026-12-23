// Corre un guion fuera del motor con el nivel en el formato de texto de gen_trace*.cjs.
// Uso: guion <nivel.txt> <guion.txt>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

#define main parity_main
#include "parity.cpp"
#undef main
#include "RCCore/RCScript.h"

int main(int, char** Args)
{
	World W = Load(Args[1]);
	std::ifstream File(Args[2]);
	std::stringstream Text;
	Text << File.rdbuf();
	Script Play;
	std::string Error;
	if (!Play.Load(Text.str(), Error)) { std::printf("%s: %s\n", Args[2], Error.c_str()); return 1; }
	Sim S(W, Play.Wheel, Play.bEasy);
	S.T = Play.Phase;
	while (!Play.Finished(S)) { const Input In = Play.Next(S, FixedDt); S.Step(FixedDt, In); }
	std::printf("%s: %s en %.2f s, caídas %d, quesitos %d de %d\n", Play.Level.c_str(), S.bDone ? "META" : "no llega", S.Time, S.Falls,
		static_cast<int>(std::count_if(W.Bits.begin(), W.Bits.end(), [](const Bit& B) { return B.bGot; })), static_cast<int>(W.Bits.size()));
	return !S.bDone || S.Falls;
}
