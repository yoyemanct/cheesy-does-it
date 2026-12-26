// Pruebas de RCUICore fuera del motor. Escribe además cada pantalla como JSON para fotografiarla (foto.cjs).
// Uso: ui_test carpeta_letras carpeta_salida textos.tsv   (carpeta_letras: lo que escribe letras.py)
#include "RCUI/Core/RCUICore.h"
#include "RCUI/Core/RCUILang.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
using namespace rcui;

static int Bad = 0, Total = 0;
#define CHECK(C) do { ++Total; if (!(C)) { ++Bad; std::printf("FALLA linea %d: %s\n", __LINE__, #C); } } while (0)

static const char* const Texts[] = {
#define RCT(Id, Text) Text,
#include "RCUI/Core/RCUITexts.inl"
#undef RCT
};
static const char* const Ids[] = {
#define RCT(Id, Text) "Ui" #Id,
#include "RCUI/Core/RCUITexts.inl"
#undef RCT
};
static Lang Table;
static std::string LetterFolder;
static std::string InTable(int L, const std::string& Key) { const std::string* S = Table.Find(L, Key); if (!S) { ++Bad; std::printf("falta en la tabla: %s\n", Key.c_str()); } return S ? *S : "?"; }

struct Fake : Host
{
	std::map<unsigned, float> Adv[3];
	float Tall[3] = {1.2f, 1.2f, 1.2f};
	bool bLong = false, bWide = false;
	int Tongue = 0;
	mutable std::map<unsigned, int> Missing;
	std::string Log;
	Model M;
	UI* U = nullptr;
	// textos inventados con letras de ancho completo y sin espacios, como en japonés y chino: 6 letras por cada 10 del español
	static std::string Wide(const std::string& S)
	{
		std::string R;
		size_t Letters = 0;
		for (size_t I = 0; I < S.size(); ++I)
		{
			if (S[I] == '{') { R += S.substr(I, 3); I += 2; }
			else if ((static_cast<unsigned char>(S[I]) & 0xC0) != 0x80 && Letters++ % 5 < 3) R += S[I] == '.' || S[I] == ',' ? "、" : "国";
		}
		return R;
	}
	std::string Text(EText Id) const override
	{
		std::string S = InTable(Tongue, Ids[static_cast<int>(Id)]);
		if (bWide) return Wide(S);
		if (!bLong) return S;
		// textos 30 % más largos, como en otros idiomas
		const size_t Extra = (S.size() * 3 + 9) / 10;
		for (size_t I = 0; I < Extra; ++I) S += I % 6 == 2 ? ' ' : 'e';
		return S;
	}
	Vec2 Measure(EFont F, float Size, const std::string& S) const override
	{
		float X = 0;
		for (size_t I = 0; I < S.size();)
		{
			const unsigned char C = static_cast<unsigned char>(S[I]);
			unsigned Code = C;
			int N = 1;
			if (C >= 0xE0) { Code = C & 0x0F; N = 3; } else if (C >= 0xC0) { Code = C & 0x1F; N = 2; }
			for (int K = 1; K < N; ++K) Code = Code << 6 | (static_cast<unsigned char>(S[I + static_cast<size_t>(K)]) & 0x3F);
			const auto At = Adv[static_cast<int>(F)].find(Code);
			if (Code >= 0x3000 && bWide) X += 1; else if (At == Adv[static_cast<int>(F)].end()) ++Missing[Code]; else X += At->second;
			I += static_cast<size_t>(N);
		}
		return {X * Size, Tall[static_cast<int>(F)] * Size};
	}
	void Mode(EMode To) { M.Mode = To; U->Enter(To); }
	void PlayLevel(int I) override { Log += "nivel" + std::to_string(I) + " "; Mode(EMode::Play); }
	void Resume() override { Log += "seguir "; Mode(EMode::Play); }
	void LastCheck() override { Log += "control "; Mode(EMode::Play); }
	void StartOver() override { Log += "repetir "; Mode(EMode::Play); }
	void ToMenu() override { Log += "menu "; M.Duel.bActive = M.Race.bActive = false; Mode(EMode::Menu); }
	void Quit() override { Log += "salir "; }
	void OpenStore() override { Log += "tienda "; }
	void Wear(bool bScarf, int I) override { (bScarf ? M.ScarfIndex : M.CheeseIndex) = I; }
	void SetGhost(bool b) override { M.bGhost = b; }
	void PlayDaily() override { Log += "desafio "; M.Daily.bActive = true; Mode(EMode::Play); }
	void WatchReplay() override { Log += "repeticion "; M.Replay.bActive = true; Mode(EMode::Play); }
	void SetMouse(int I) override { M.MouseIndex = I; }
	void SetEasy(bool b) override { M.bEasy = b; Log += "equilibrio "; }
	void SetMeter(int V) override { M.Meter = V; }
	void SetShake(bool b) override { M.bShake = b; }
	void SetHints(bool b) override { M.bHints = b; }
	void ChangeLanguage(int D) override { Speak((Tongue + D + Table.Count()) % Table.Count()); }
	void ReadLetters(const std::string& File)
	{
		std::ifstream In(File);
		std::string LineText;
		int Font = 0;
		for (auto& Each : Adv) Each.clear();
		while (std::getline(In, LineText))
		{
			std::istringstream S(LineText);
			if (LineText[0] == 'F') { char C; float A, D; S >> C >> Font >> A >> D; Tall[Font] = A + D; }
			else { unsigned Code; float A; S >> Code >> A; Adv[Font][Code] = A; }
		}
		if (Adv[2].empty()) { ++Bad; std::printf("no se pudo leer %s\n", File.c_str()); }
	}
	void Speak(int L)
	{
		Tongue = L;
		ReadLetters(LetterFolder + "/letras_" + Table.Code(L) + ".txt");
		M.Languages = Table.Count();
		M.Language = InTable(L, "Idioma");
		M.Decimal = InTable(L, "Decimal");
		M.Folder = Table.Code(L) == "es" ? "" : Table.Code(L) + "/";
		for (Level& Each : M.Levels)
		{
			EText N, T;
			int G, O;
			Known(Each.Id, N, T, G, O);
			Each.Name = Text(N);
			Each.Text = Text(T);
		}
		const char* const R[] = {"MouseCrumb", "MouseCinnamon", "MouseSmoke", "MouseCocoa"};
		for (size_t I = 0; I < M.Mice.size(); ++I) M.Mice[I] = Say(R[I]);
		M.Graphics[0] = Text(EText::Borderless); M.Graphics[2] = Text(EText::Medium); M.Graphics[3] = Text(EText::Yes);
	}
	std::string Say(const std::string& Key) const { const std::string S = InTable(Tongue, Key); return bWide ? Wide(S) : S; }
	void ChangeVolume(int W, int S) override { M.Volume[W] = std::min(1.0, std::max(0.0, M.Volume[W] + S * 0.1)); }
	void ChangeGraphics(int, int) override { Log += "imagen "; }
	void ApplyGraphics() override { Log += "aplicar "; }
	void StartFriends(const std::vector<Seat>& L) override { Log += "amigos" + std::to_string(L.size()) + " "; M.Duel.bActive = true; Mode(EMode::Play); }
	std::vector<Seat> Last;
	void StartRace(const std::vector<Seat>& L, int I) override { Last = L; Log += "carrera" + std::to_string(L.size()) + "en" + std::to_string(I) + " "; M.Race.bActive = true; Mode(EMode::Play); }
	int Clicks = 0, Rematches = 0;
	void Sound() override { ++Clicks; }
	void RematchSound() override { ++Rematches; }
	void Rematch() override { Log += "revancha "; Mode(EMode::Play); }
};

static std::string Folder;
static float W = 1920, H = 1080;
static std::string Quote(const std::string& S) { std::string R = "\""; for (char C : S) { if (C == '"' || C == '\\') R += '\\'; R += C; } return R + "\""; }

struct Bench
{
	Fake F;
	UI U{F};
	std::string Prefix;
	Bench(const char* Letters)
	{
		F.U = &U;
		(void)Letters;
		F.ReadLetters(LetterFolder + "/letras_es.txt");
		Model& M = F.M;
		const char* Where[] = {"cueva", "paris", "abuela", "relojero", "japon", "cielo1", "china", "cielo2", "cielo3", "noche", "puerto"};
		for (int I = 0; I < 11; ++I)
		{
			Level L;
			L.Id = Where[I];
			EText N, T; int O;
			Known(L.Id, N, T, L.Grade, O);
			L.bRace = I == 1 || I == 5;
			L.Name = F.Text(N); L.Text = F.Text(T); L.GameIndex = I + 10; L.BitsTotal = 12;
			if (I < 2) { L.Best = I ? 58.32 : 41.2; L.Bits = I ? 9 : 12; L.Gold = 52; L.Silver = 60; L.Bronze = 75; }
			M.Levels.push_back(L);
		}
		M.LevelIndex = 1;
		M.Mice = {"Miga", "Canela", "Humo", "Cacao"};
		M.bFriends = M.bBots = true;
		M.Graphics[1] = "1920 x 1080";
		M.Checks = {.18, .3, .45, .55, .7, .85, .9, .96};
		F.Speak(0);
	}
	void Frame(double Dt = 0.02) { U.Draw(F.M, W, H, Dt); }
	void Tap(EKey K) { U.KeyDown(K, false); U.KeyUp(K); Frame(); }
	std::string On() { return U.Focus() < static_cast<int>(U.Labels().size()) ? U.Labels()[static_cast<size_t>(U.Focus())] : "?"; }
	void Click(const std::string& Name)
	{
		// recorre la pantalla hasta dar con el elemento (prueba también la zona pulsable)
		for (float Y = 5; Y < H; Y += 10) for (float X = 5; X < W; X += 20)
		{
			(void)Name;
			U.PointerMove(X, Y);
			if (On() == Name) { U.PointerDown(X, Y); U.PointerUp(X, Y); Frame(); return; }
		}
		CHECK(!"no se encontro");
	}
	void Shot(const std::string& Name)
	{
		const std::vector<Cmd>& C = U.Draw(F.M, W, H, 1.0);
		int Layers = 0, Out = 0;
		std::ofstream O(Folder + "/" + Prefix + Name + ".json");
		O << "{\"w\":" << W << ",\"h\":" << H << ",\"c\":[";
		for (size_t I = 0; I < C.size(); ++I)
		{
			const Cmd& X = C[I];
			Layers = std::max(Layers, X.Layer + 1);
			if (X.Kind == ECmd::Text && X.Angle == 0 && (X.X < -1 || X.X + X.W > W + 1 || X.Y < -1 || X.Y + X.H > H + 1)) { ++Out; std::printf("fuera: %s %s\n", Name.c_str(), X.S.c_str()); }
			O << (I ? "," : "") << "{\"k\":" << static_cast<int>(X.Kind) << ",\"x\":" << X.X << ",\"y\":" << X.Y << ",\"w\":" << X.W << ",\"h\":" << X.H << ",\"r\":" << X.Radius << ",\"c\":" << X.Rgb << ",\"a\":" << X.A
				<< ",\"s\":" << Quote(X.S) << ",\"f\":" << static_cast<int>(X.Font) << ",\"z\":" << X.Size << ",\"o\":" << X.Outline << ",\"t\":" << X.Thick << ",\"g\":" << X.Angle << ",\"px\":" << X.PivotX << ",\"py\":" << X.PivotY << ",\"l\":" << X.Layer << ",\"p\":[";
			for (size_t P = 0; P < X.Points.size(); ++P) O << (P ? "," : "") << X.Points[P].X << "," << X.Points[P].Y;
			O << "]}";
		}
		O << "]}";
		CHECK(Out == 0);
		if (Prefix.empty()) std::printf("  %-14s %3zu dibujos en %2d capas\n", Name.c_str(), C.size(), Layers);
	}
	// una carrera a medias: puestos 2.º, 1.º, 4.º y 3.º
	void Race(int Count)
	{
		RaceView& R = F.M.Race;
		R = RaceView();
		R.bActive = true;
		R.Where = F.M.Levels[1].Name;
		R.Route = {{0, 0, 0}, {0, 0, -40}, {0, 0, -77}, {27, 0, -80}, {28, 0, -110}, {28, 0, -140}, {10, 0, -165}, {0, 0, -200}};
		R.T = 41.37;
		const double At[] = {.52, .61, .3, .47}, Lean[] = {.72, -.3, .1, -.85};
		const int Devices[] = {KeysA, KeysB, 0, 1};
		const Vec3 Spot[] = {{28, 0, -100}, {27, 0, -120}, {1, 0, -74}, {14, 0, -79}};
		for (int I = 0; I < Count; ++I)
		{
			RacePlayer P;
			P.Name = F.M.Mice[static_cast<size_t>(I)]; P.Device = Devices[I]; P.At = At[I]; P.Lean = Lean[I]; P.bMeter = true; P.Spot = Spot[I];
			for (int J = 0; J < Count; ++J) { P.Place += At[J] > At[I]; if (J != I) P.Pins.push_back({J, {.3f + .14f * static_cast<float>(J), .42f}}); }
			R.Players.push_back(P);
		}
		if (Count > 1) { R.Players[1].Charge = .7; R.Players[1].Ring = {.62f, .5f}; }
	}
	void RaceShots()
	{
		Model& M = F.M;
		F.Mode(EMode::Menu); U.Room.Reset(4, true); U.Open(EScreen::Friends); Frame(); U.LobbyKey(KeysA, EKey::Down);
		M.bRaceBots = true; U.LobbyKey(4, EKey::Accept); U.LobbyKey(4, EKey::Accept); Shot("sala_carrera_maquina"); U.LobbyKey(4, EKey::Back); U.LobbyKey(4, EKey::Back); M.bRaceBots = false;
		for (int N = 1; N <= 2; ++N) // una o dos personas contra la máquina
		{
			Race(4); M.Race.Views = N;
			for (size_t I = static_cast<size_t>(N); I < 4; ++I) { M.Race.Players[I].Device = Machine; M.Race.Players[I].bMeter = false; }
			const std::string Name = N == 1 ? "carrera1" : "carrera2_maquina";
			F.Mode(EMode::Play); M.Race.Players[0].bRetry = true; Shot(Name); M.Race.T = -2.2; Shot(Name + "_cuenta");
			M.Race.T = 80; M.Race.bDone = true; for (size_t I = 0; I < 4; ++I) M.Race.Players[I].Finish = 71.5 + 2.3 * M.Race.Players[I].Place;
			F.Mode(EMode::End); if (N == 1) Shot(Name + "_final");
		}
		M.Race = RaceView(); F.Mode(EMode::Menu); U.Open(EScreen::Friends); Frame();
		U.LobbyKey(KeysA, EKey::Accept); Shot("sala_carrera_solo"); U.LobbyKey(KeysA, EKey::Accept); U.LobbyKey(KeysB, EKey::Accept); U.LobbyKey(KeysB, EKey::Accept); U.LobbyKey(3, EKey::Accept); U.LobbyKey(3, EKey::Accept); Shot("sala_carrera");
		U.LobbyKey(KeysA, EKey::Up);
		for (int N = 2; N <= 4; ++N)
		{
			const std::string Name = "carrera" + std::to_string(N);
			Race(N); F.Mode(EMode::Play); Shot(Name);
			M.Race.T = -1.4; Shot(Name + "_cuenta"); M.Race.T = .3; Shot(Name + "_ya");
			M.Race.T = 73.2; M.Race.Left = 28.6;
			M.Race.Players[1].Finish = 71.8; M.Race.Players[1].At = 1; Shot(Name + "_llega");
			M.Race.Left = 9.2; M.Race.Players[0].Lifted = 2; if (N > 2) { M.Race.Players[2].Message = F.Say("Checkpoint"); M.Race.Players[2].MessageOpacity = 1; M.Race.Players[2].bRetry = true; }
			Shot(Name + "_aviso");
			F.Mode(EMode::Pause); if (N == 2) Shot(Name + "_pausa");
			M.Race.bDone = true; M.Race.Players[0].Finish = 84.05; F.Mode(EMode::End); Shot(Name + "_final"); if (N == 4) AgainRace();
		}
		M.Race = RaceView();
	}
	// la demo: la cueva y París abiertos; el resto, con candado
	void Demo(bool bStore)
	{
		Model& M = F.M;
		M.bDemo = M.bRaceBots = true; M.bPlaza = false; M.bStore = bStore;
		M.Levels.erase(M.Levels.begin() + 9); // «París de noche» no está en el juego
		for (size_t I = 0; I < M.Levels.size(); ++I) { M.Levels[I].bLocked = I > 1; M.Levels[I].bRace = I == 1; }
	}
	std::string T(EText Id) { return F.Text(Id); }
	bool Has(const std::string& S) { for (const Cmd& C : U.Draw(F.M, W, H, .01)) if (C.Kind == ECmd::Text && C.S == S) return true; return false; }
	// pulido 1: lo que se corrigió al mirar las capturas de Unreal
	void Polish()
	{
		Model& M = F.M;
		M.bNewcomer = false; F.Mode(EMode::Menu); U.Open(EScreen::Settings); Frame();
		const int Last = M.Languages > 1 ? 5 : 4;
		for (int I = 0; I < Last; ++I) Tap(EKey::Down);
		CHECK(On() == T(EText::Credits)); Shot("ajustes_creditos"); Tap(EKey::Accept); CHECK(U.Screen() == EScreen::Credits); Shot("creditos");
		U.KeyDown(EKey::Down, false); Tap(EKey::Accept); CHECK(U.Screen() == EScreen::Credits); // sin nada que elegir, no pasa nada
		Tap(EKey::Back); CHECK(U.Screen() == EScreen::Settings); CHECK(On() == T(EText::Credits));
		F.Mode(EMode::Pause); U.Open(EScreen::Settings); Frame(); CHECK(!Has(T(EText::Credits)));
		// todos pegados: ningún número tapa a otro, ni en la barra ni en el mapa
		for (const double Where : {0.0, .31, 1.0})
			for (int N = 2; N <= 4; ++N)
			{
				Race(N); F.Mode(EMode::Play);
				for (int I = 0; I < N; ++I) { M.Race.Players[static_cast<size_t>(I)].At = std::min(1.0, Where + .002 * I); M.Race.Players[static_cast<size_t>(I)].Place = N - 1 - I; M.Race.Players[static_cast<size_t>(I)].Spot = {28, 0, -110. - I}; M.Race.Players[static_cast<size_t>(I)].Pins.clear(); }
				if (Where > 0 && Where < 1) Shot("pegados" + std::to_string(N));
				std::vector<const Cmd*> Dots, Map;
				for (const Cmd& C : U.Draw(M, W, H, .01)) if (C.Kind == ECmd::Box) { if (C.W == 18 && C.H == 18) Dots.push_back(&C); if (C.W == 36 && C.H == 36 && N == 3) Map.push_back(&C); }
				CHECK(static_cast<int>(Dots.size()) == N * (N - 1)); if (N == 3) CHECK(Map.size() == 3);
				if (Where > 0 && Where < 1) for (size_t A = 0; A < Dots.size(); ++A) for (size_t B = A + 1; B < Dots.size(); ++B) CHECK(std::fabs(Dots[A]->Y - Dots[B]->Y) > 1 || std::fabs(Dots[A]->X - Dots[B]->X) >= 17);
				for (size_t A = 0; A < Map.size(); ++A) for (size_t B = A + 1; B < Map.size(); ++B) CHECK(std::hypot(Map[A]->X - Map[B]->X, Map[A]->Y - Map[B]->Y) >= 38);
			}
		M.Race = RaceView();
		// la cuenta sale de los tiempos que se ven
		M.LevelIndex = 1; Level& L = M.Levels[1]; const Level Kept = L; L.Gold = 60; L.Silver = 72; L.Bronze = 90;
		M.Time = 72.766; M.PreviousBest = -1; M.bRecord = true; F.Mode(EMode::End); CHECK(Has(Fill(T(EText::MissingFor), {Seconds(.76, M.Decimal), T(EText::TheSilver)}))); Shot("meta_bronce");
		M.Time = 72.004; CHECK(!Has(Fill(T(EText::MissingFor), {Seconds(0, M.Decimal), T(EText::TheSilver)}))); CHECK(Medal(L, 72.004) == 2 && Medal(L, 72.01) == 1);
		M.PreviousBest = 72.008; CHECK(!Has(Fill(T(EText::LessTime), {Seconds(0, M.Decimal)})));
		L = Kept;
	}
	// volver a jugar: revancha, repetición, fantasma, desafío y premios
	void AgainShots()
	{
		Model& M = F.M; const Model Kept = M;
		// los de RCCore/RCAwards.cpp
		struct Give { const char* Id; ENeed Kind; int Need; uint32_t Rgb; };
		for (const Give& G : {Give{"queso_campo", ENeed::Points, 0, 0xf6b93b}, {"queso_luna", ENeed::Points, 3, 0xf4ecd8}, {"queso_brasa", ENeed::Points, 8, 0xe8742c}, {"queso_cera", ENeed::Points, 14, 0xb3202c}, {"queso_noche", ENeed::Points, 21, 0x3f5f9e}, {"queso_oro", ENeed::Golds, 10, 0xffc21a},
			{"bufanda_propia", ENeed::Points, 0, 0x1f9aa0}, {"bufanda_mostaza", ENeed::Points, 1, 0xe0a21b}, {"bufanda_menta", ENeed::Points, 5, 0x4fb286}, {"bufanda_cereza", ENeed::Points, 11, 0xc22a4a}, {"bufanda_lavanda", ENeed::Points, 17, 0x9a7fd1}, {"bufanda_diario", ENeed::Streak, 3, 0xf07f3c}, {"bufanda_semana", ENeed::Streak, 7, 0x2f6fd6}, {"bufanda_oro", ENeed::Golds, 5, 0xffd34d}})
		{
			Prize P; P.Name = F.Say(std::string("Award_") + G.Id); P.Rgb = G.Rgb; P.Kind = G.Kind; P.Need = G.Need; P.Have = std::min(G.Need, G.Kind == ENeed::Points ? 6 : G.Kind == ENeed::Golds ? 1 : 2); P.bLocked = P.Have < P.Need;
			(G.Id[0] == 'q' ? M.Cheeses : M.Scarves).push_back(P);
		}
		F.Mode(EMode::Menu); U.Open(EScreen::Garage); Frame(); CHECK(U.Focus() == M.MouseIndex);
		Tap(EKey::Down); CHECK(On() == F.Say("Award_queso_campo")); Tap(EKey::Right); Tap(EKey::Accept); CHECK(M.CheeseIndex == 1); Shot("queso");
		Tap(EKey::Right); Shot("queso_cerrado"); Tap(EKey::Accept); CHECK(M.CheeseIndex == 1); // con candado no se pone
		Tap(EKey::Down); Tap(EKey::Right); Tap(EKey::Right); Tap(EKey::Right); Shot("bufanda"); Tap(EKey::Accept); CHECK(M.ScarfIndex == 0);
		F.Mode(EMode::Menu); U.Open(EScreen::Menu); CHECK(F.bWide || !Has(F.Text(EText::Daily))); M.Daily.bReady = true; M.bNewcomer = true; CHECK(F.bWide || !Has(F.Text(EText::Daily))); M.bNewcomer = false; M.Daily.Level = 1; M.Daily.Goal = EGoal::Silver; M.Daily.Limit = 60; M.Daily.Streak = 3; M.Daily.Longest = 9; M.Daily.MinutesLeft = 500;
		F.Mode(EMode::Menu); Frame(); Shot("menu_desafio"); Tap(EKey::Down); CHECK(On() == F.Text(EText::Daily)); Tap(EKey::Accept); Frame(); Shot("desafio");
		M.Daily.Goal = EGoal::Bits; M.Daily.Streak = 1; M.Daily.Longest = 1; M.Daily.MinutesLeft = 5; Shot("desafio_quesitos"); M.Daily.Goal = EGoal::Clean; Shot("desafio_limpio"); M.Daily.bDone = true; Shot("desafio_hecho"); M.Daily.bDone = false;
		Tap(EKey::Back); Frame(); CHECK(On() == F.Text(EText::Daily)); Tap(EKey::Accept); F.Log.clear(); Tap(EKey::Accept); CHECK(F.Log.find("desafio") != std::string::npos && M.Mode == EMode::Play);
		M.Time = 61.4; M.Falls = 2; M.Daily.Goal = EGoal::Silver; M.Daily.Streak = 3; F.Mode(EMode::End); Shot("final_desafio"); M.Daily.Goal = EGoal::Bits; Shot("final_desafio_no");
		CHECK(On() == F.Text(EText::Again)); M.Daily.bJustWon = M.Daily.bDone = true; M.Won = {{false, 2}, {true, 5}}; M.Daily.Goal = EGoal::Silver; M.Time = 59.24; M.Bits = 9; Shot("final_desafio_si"); M.Time = 61.4; M.Replay.bReady = true; F.Log.clear(); Tap(EKey::Back); CHECK(M.Mode == EMode::Menu);
		M.Daily = DailyView(); M.Daily.bJustWon = true; M.Won = {{true, 5}}; F.Mode(EMode::End); Shot("final_premio_desafio"); CHECK(!Has(F.Text(EText::DailyMissed))); M.Daily.bJustWon = false; M.Won.clear(); M.Replay.bReady = false; F.Mode(EMode::End); Shot("final_proximo"); M.Falls = 23; Shot("final_proximo_ancho"); M.Falls = 2; M.Replay.bReady = true; M.Won = {{true, 1}}; F.Mode(EMode::End); Shot("final_premio"); M.Won = {{false, 99}, {true, -4}}; Frame(); M.Won.clear(); Tap(EKey::Up); CHECK(On() == F.Text(EText::WorstFall)); F.Log.clear(); Tap(EKey::Accept); CHECK(F.Log == "repeticion ");
		M.Replay.At = .4; Shot("repeticion"); CHECK(!U.KeyDown(EKey::Accept, false)); U.KeyUp(EKey::Accept);
		for (const int Falls : {1, 5, 12}) { M.Replay.Falls = Falls; Shot("caidas_" + std::to_string(Falls)); CHECK(Has(Falls == 1 ? F.Text(EText::Tumble1) : std::to_string(Falls) + F.Text(EText::Tumbles).substr(3))); CHECK(!Has(F.Text(EText::Replay)) && !Has(F.Text(EText::Skip))); }
		M.Replay.bActive = false; for (const int Falls : {1, 12}) { M.Replay.Falls = Falls; F.Mode(EMode::End); Shot("final_caidas_" + std::to_string(Falls)); CHECK(On() == F.Text(EText::NextPlace) || On() == F.Text(EText::Again)); Tap(EKey::Up); CHECK(On() != F.Text(EText::NextPlace) && On() != F.Text(EText::Again)); F.Log.clear(); Tap(EKey::Accept); CHECK(F.Log == "repeticion "); M.Replay.bActive = false; }
		M.Daily.bActive = true; F.Mode(EMode::End); Shot("final_desafio_caidas"); M.Daily.bActive = false; M.Replay.Falls = 0; F.Mode(EMode::Play);
		M.Replay.bActive = false; M.Progress = .5; M.GhostAt = .56; M.bGap = true; M.GhostGap = .42; Shot("fantasma"); M.GhostGap = -1.3; M.GhostAt = .47; Shot("fantasma_ganando"); M.bGhost = false; CHECK(!Has("-" + std::string("1") + M.Decimal + "3")); M.bGhost = true;
		M.Levels[1].bGhost = true; F.Mode(EMode::Menu); U.Open(EScreen::Settings); Frame(); Shot("ajustes_fantasma"); CHECK(Has(F.Text(EText::Ghost)));
		M = Kept;
	}
	void AgainRace()
	{
		Model& M = F.M; const Model Kept = M;
		M.Replay.bReady = true; for (size_t I = 0; I < M.Race.Players.size(); ++I) M.Race.Players[I].Wins = static_cast<int>(I == 2 ? 12 : 2 - std::min<size_t>(2, I));
		F.Mode(EMode::End); Shot("revancha"); CHECK(On() == F.Text(EText::Again) || !On().empty()); F.Log.clear(); Tap(EKey::Down); CHECK(On() == F.Text(EText::WorstFall)); Tap(EKey::Accept); CHECK(F.Log == "repeticion ");
		M.Replay.Player = 1; M.Replay.By = 0; M.Replay.At = .7; Shot("repeticion_empujon"); M.Replay.Player = 9; M.Replay.By = 7; Frame();
		M = Kept;
	}
	void DemoShots()
	{
		Demo(true); Model& M = F.M;
		F.Mode(EMode::Menu); Shot("demo_menu");
		U.Open(EScreen::Places); Shot("demo_lugares"); Tap(EKey::Right); Shot("demo_cerrado"); for (int I = 0; I < 4; ++I) Tap(EKey::Right); Shot("demo_cerrado2");
		U.Open(EScreen::Friends); Frame(); U.LobbyKey(KeysA, EKey::Accept); Shot("demo_sala");
		M.Time = 58.32; M.PreviousBest = 60.06; M.bRecord = true; M.Bits = 9; M.BitsTotal = 12; F.Mode(EMode::End); Shot("demo_meta"); Tap(EKey::Accept); Shot("demo_fin");
		M.bStore = false; Shot("demo_fin_sin_boton"); F.Mode(EMode::Menu); Frame(); U.Open(EScreen::Places); Frame(); Tap(EKey::Right); Shot("demo_cerrado_sin_boton");
	}
	void AllShots()
	{
		Model& M = F.M;
		F.Mode(EMode::Menu); Shot("menu");
		U.Open(EScreen::Places); Shot("lugares");
		U.Open(EScreen::Garage); Shot("rueda");
		U.Open(EScreen::Friends);
		U.Room.Press(KeysA, EKey::Accept); U.Room.Press(KeysA, EKey::Accept); U.Room.Press(3, EKey::Accept); U.Room.Press(3, EKey::Accept); U.Room.Press(4, EKey::Accept);
		Shot("amigos"); U.Room.Press(4, EKey::Accept); Shot("amigos_listos");
		U.Open(EScreen::Settings); Shot("ajustes0"); for (int I = 1; I < 4; ++I) { Tap(EKey::Tab); Shot("ajustes" + std::to_string(I)); }
		F.Mode(EMode::Play);
		M.Time = 23.48; M.Bits = 4; M.BitsTotal = 12; M.Progress = .34; M.bMeter = true; M.Mouse = {.54f, .65f}; M.Lean = .78; Shot("partida");
		M.Lean = -.5; M.bPad = true; Shot("partida_mando"); M.bPad = false;
		// la cueva: cada lección con su tecla o su botón, y el tramo sin lección sin aviso
		M.Lean = 0; M.bLessons = true; M.Lesson = ""; Frame(1); const size_t Quiet = U.Draw(M, W, H, 1.0).size();
		for (const auto& [Id, Key, Pad] : {std::array{"rodar", "W", "RT"}, {"girar", "A D", "L"}, {"equilibrio", "Q E", "LB RB"}, {"frenar", "S", "LT"}, {"saltar", "Espacio", "A"}, {"cargar", "Espacio", "A"}, {"todo", "Espacio", "A"}})
			for (const bool bPad : {false, true})
			{
				M.Lesson = Id; M.bPad = bPad;
				const std::vector<Cmd>& Seen = U.Draw(M, W, H, 1.0);
				bool bKey = false;
				for (const Cmd& C : Seen) bKey |= C.Kind == ECmd::Text && C.S == (bPad || std::string(Key) != "Espacio" ? std::string(bPad ? Pad : Key) : F.Text(EText::KeySpace));
				CHECK(bKey); CHECK(Seen.size() > Quiet);
				Shot(std::string("leccion_") + Id + (bPad ? "_mando" : ""));
			}
		M.bLessons = false; M.Lesson = ""; M.bPad = false; M.Lean = -.5;
		M.Lean = .1; M.Charge = .68; M.Ring = {.585f, .5f}; M.Time = 47.1; M.Progress = .78; M.Message = F.Say("Checkpoint"); M.MessageOpacity = 1; Shot("salto");
		M.Charge = -1; M.MessageOpacity = 0; M.Falls = 2;
		F.Mode(EMode::Pause); Shot("pausa");
		M.bLostPad = true; Shot("pausa_mando_perdido"); CHECK(Has(T(EText::PadLost))); M.bLostPad = false; Frame(); CHECK(!Has(T(EText::PadLost)));
		M.Time = 58.32; M.PreviousBest = 60.06; M.bRecord = true; M.Bits = 9; F.Mode(EMode::End); Shot("meta");
		M.LevelIndex = 9; M.bRecord = false; Shot("meta_sin_medallas"); M.LevelIndex = 1;
		M.Duel.bActive = true; M.Duel.Players = {{M.Mice[0], 3, true, {.32f, .7f}}, {M.Mice[1], 4, true, {.4f, .6f}}, {M.Mice[2], 1, true, {.24f, .4f}}, {M.Mice[3], 2, false, {}, true}};
		F.Mode(EMode::Play); Shot("duelo");
		M.Duel.bDone = true; M.Duel.Winner = 1; M.Duel.Players[1].Points = 5; F.Mode(EMode::End); Shot("duelo_final");
		M.Duel = DuelView(); M.bPad = true; F.Mode(EMode::Menu); Shot("menu_mando"); M.bPad = false;
		RaceShots();
		AgainShots();
	}
};

int main(int Count, char** Args)
{
	const char* Letters = Count > 1 ? Args[1] : "letras.txt";
	LetterFolder = Letters;
	Folder = Count > 2 ? Args[2] : ".";

	// tabla de idiomas
	{
		std::ifstream In(Count > 3 ? Args[3] : "textos.tsv");
		std::stringstream All;
		All << In.rdbuf();
		CHECK(Table.Parse(All.str()) && Table.Count() >= 2 && Table.Code(0) == "es" && Table.Code(1) == "en");
		CHECK(Table.Pick("es-CL") == 0 && Table.Pick("en_US") == 1 && Table.Pick("fr-FR") == 1);
		CHECK(Table.Count() == 5 && Table.Pick("pt-BR") == 2 && Table.Pick("ja-JP") == 3 && Table.Pick("zh-Hans-CN") == 4);
		CHECK(Pieces("去“哪”，").size() == 2);
		for (size_t I = 0; I < std::size(Ids); ++I) CHECK(InTable(0, Ids[I]) == Texts[I]); // el español de reserva es el mismo
		for (const std::string& Key : Table.Keys())
		{
			for (int L = 1; L < Table.Count(); ++L) for (const char* Slot : {"{0}", "{1}", "{2}"}) CHECK((InTable(0, Key).find(Slot) == std::string::npos) == (InTable(L, Key).find(Slot) == std::string::npos));
			if (Key.compare(0, 2, "Ui") == 0) CHECK(std::count(std::begin(Ids), std::end(Ids), Key) == 1); // ninguna fila sobra
		}
		Lang Half; CHECK(Half.Parse("\xEF\xBB\xBF" "clave\tes\ten\tnota\r\nA\tuno\tone\t\r\nB\tdos\t\tx\r\n") && Half.Count() == 1 && *Half.Find(0, "B") == "dos"); // a medias no se ofrece
		CHECK(Pieces("uno dos").size() == 2 && Pieces("国国、（国）").size() == 3 && Pieces("国 abc国").size() == 3);
	}

	// cuentas
	CHECK(Time(58.32) == "0:58.32" && Time(75) == "1:15.00" && Time(-1) == "0:00.00" && Seconds(6.32) == "6,32" && Seconds(6.32, ".") == "6.32");
	CHECK(Fill("{0} de {1}", {"3", "8"}) == "3 de 8" && Fill("{2}x", {"a"}) == "x");
	const std::vector<Vec3> Route = {{0, 0, 0}, {0, 0, -10}, {10, 0, -10}, {10, 0, -30}};
	CHECK(std::fabs(Progress(Route, -1, {0, 0, -5}) - 0.125) < 1e-9 && std::fabs(Progress(Route, 1, {10, 0, -20}) - 0.75) < 1e-9);
	CHECK(Progress(Route, -1, {0, 0, 50}) == 0 && std::fabs(Progress(Route, 9, {10, 0, -99}) - 1) < 1e-9 && Progress({}, 0, {}) == 0);
	CHECK(CheckMarks(Route).size() == 2 && std::fabs(CheckMarks(Route)[1] - 0.5) < 1e-9);
	Level L; L.Gold = 52; L.Silver = 60; L.Bronze = 75;
	CHECK(Medal(L, 52) == 3 && Medal(L, 58) == 2 && Medal(L, 75) == 1 && Medal(L, 80) == 0 && Medal(L, -1) == 0 && Medal(Level(), 1) == 0);
	CHECK(std::string(Art("cielo2")) == "cielo2" && std::string(Art("paris2")) == "paris" && std::string(Art("otro")) == "cueva");

	// sala
	{
		Lobby R; R.Reset(4, true);
		CHECK(!R.CanStart() && R.Press(KeysA, EKey::Left) == Lobby::EResult::None);
		CHECK(R.Press(KeysA, EKey::Accept) == Lobby::EResult::Changed && R.Find(KeysA) == 0 && !R.CanStart());
		R.Press(7, EKey::Accept);
		R.Press(7, EKey::Left); CHECK(R.Seats[1].Mouse == 3);            // salta el ratón ya tomado
		R.Press(KeysA, EKey::Accept); CHECK(R.Press(KeysA, EKey::Accept) == Lobby::EResult::None); // falta el mando 7
		R.Press(7, EKey::Accept); CHECK(R.CanStart() && R.Press(7, EKey::Accept) == Lobby::EResult::Start);
		const std::vector<Seat> Four = R.Line(); CHECK(Four.size() == 4);
		for (size_t A = 0; A < 4; ++A) for (size_t B = A + 1; B < 4; ++B) CHECK(Four[A].Mouse != Four[B].Mouse);
		CHECK(R.Press(7, EKey::Back) == Lobby::EResult::Changed && R.Seats[1].State == Seat::EState::Picking);
		R.Press(7, EKey::Back); CHECK(R.Find(7) < 0 && R.Press(7, EKey::Back) == Lobby::EResult::Exit);
		Lobby S; S.Reset(3, false); S.Press(1, EKey::Accept); S.Press(1, EKey::Accept); CHECK(!S.CanStart()); // solo y sin máquina
		for (int D = 2; D < 7; ++D) S.Press(D, EKey::Accept);
		CHECK(S.Humans() == 4 && S.Line().size() == 4);
	}

	// recorrido con teclado o mando
	{
		Bench B(Letters);
		B.F.Mode(EMode::Menu); B.Frame();
		CHECK(B.On() == "Jugar");
		B.Tap(EKey::Up); CHECK(B.On() == "Salir"); B.Tap(EKey::Down); CHECK(B.On() == "Jugar");
		B.U.KeyDown(EKey::Accept, false); B.Frame(); CHECK(B.U.Screen() == EScreen::Menu); // elige al soltar
		B.U.KeyUp(EKey::Accept); B.Frame(); CHECK(B.U.Screen() == EScreen::Places && B.On() == "París");
		B.Tap(EKey::Right); CHECK(B.On() == "La cocina de la abuela"); B.Tap(EKey::Left); B.Tap(EKey::Left); B.Tap(EKey::Left); CHECK(B.On() == "La cueva");
		B.Tap(EKey::Tab); CHECK(!B.F.M.bEasy && B.On() == "La cueva"); B.Tap(EKey::Alt); CHECK(B.F.M.bEasy);
		B.Tap(EKey::Back); CHECK(B.U.Screen() == EScreen::Menu && B.On() == "Jugar");
		B.Tap(EKey::Down); B.Tap(EKey::Down); CHECK(B.On() == "Ratón y queso"); B.Tap(EKey::Accept); CHECK(B.On() == "Miga");
		B.Tap(EKey::Right); B.Tap(EKey::Accept); CHECK(B.F.M.MouseIndex == 1);
		B.Tap(EKey::Down); CHECK(B.F.M.MouseIndex >= 0);
		B.Tap(EKey::Back); CHECK(B.On() == "Ratón y queso"); B.Tap(EKey::Down); B.Tap(EKey::Accept); CHECK(B.On() == "Idioma");
		B.Tap(EKey::Right); CHECK(B.On() == "Language" && B.F.M.Language == "English"); for (int I = 1; I < Table.Count(); ++I) B.Tap(EKey::Right); CHECK(B.On() == "Idioma");
		B.Tap(EKey::Down); CHECK(B.On() == "Modo de juego"); B.Tap(EKey::Right); CHECK(!B.F.M.bEasy); B.Tap(EKey::Left); B.Tap(EKey::Next); CHECK(B.On() == "Volumen general");
		B.Tap(EKey::Left); CHECK(std::fabs(B.F.M.Volume[0] - 0.9) < 1e-9);
		B.Tap(EKey::Next); for (int I = 0; I < 4; ++I) B.Tap(EKey::Down); CHECK(B.On() == "Aplicar imagen"); B.Tap(EKey::Accept); CHECK(B.F.Log.find("aplicar") != std::string::npos);
		B.Tap(EKey::Next); B.Tap(EKey::Next); CHECK(B.On() == "Idioma"); B.Tap(EKey::Prev); B.Tap(EKey::Back); CHECK(B.On() == "Ajustes");
		B.F.Log.clear(); B.Tap(EKey::Up); B.Tap(EKey::Up); B.Tap(EKey::Up); B.Tap(EKey::Accept); B.Tap(EKey::Accept);
		CHECK(B.F.Log == "nivel11 " && B.F.M.Mode == EMode::Play);
		CHECK(!B.U.KeyDown(EKey::Accept, false));                         // en partida no se queda con las teclas
		B.F.Mode(EMode::Pause); B.Frame(); CHECK(B.On() == "Seguir"); B.Tap(EKey::Accept); CHECK(B.F.M.Mode == EMode::Play);
		B.F.Mode(EMode::Pause); B.Frame(); B.Tap(EKey::Back); CHECK(B.F.M.Mode == EMode::Play);
		B.F.Mode(EMode::Pause); B.Frame(); B.Tap(EKey::Start); CHECK(B.F.M.Mode == EMode::Play);
		B.F.Mode(EMode::Pause); B.Frame(); for (int I = 0; I < 3; ++I) B.Tap(EKey::Down); B.Tap(EKey::Accept); CHECK(B.U.Screen() == EScreen::Settings);
		B.Tap(EKey::Down); CHECK(B.On() == "Medidor de equilibrio");       // sin Relajado o Real a media partida
		B.Tap(EKey::Back); CHECK(B.F.M.Mode == EMode::Pause && B.On() == "Ajustes");
		B.Tap(EKey::Down); B.Tap(EKey::Accept); CHECK(B.F.M.Mode == EMode::Menu && B.U.Screen() == EScreen::Places);
		B.F.Mode(EMode::Play); B.F.Mode(EMode::End); B.Frame(); CHECK(B.On() == "Siguiente lugar"); B.Tap(EKey::Right); CHECK(B.On() == "Repetir");
		B.Tap(EKey::Back); CHECK(B.U.Screen() == EScreen::Places);
		// sala
		B.U.Open(EScreen::Friends); B.Frame(); CHECK(B.U.InLobby());
		B.U.LobbyKey(KeysB, EKey::Accept); B.U.LobbyKey(KeysA, EKey::Back); B.Frame(); CHECK(B.U.InLobby() && B.U.Room.Humans() == 0);
		B.U.LobbyKey(2, EKey::Accept); B.U.LobbyKey(2, EKey::Accept); B.F.Log.clear(); B.U.LobbyKey(2, EKey::Accept); CHECK(B.F.Log == "amigos4 ");
		B.F.M.Duel.Players.resize(4); B.F.Mode(EMode::End); B.Frame(); B.Tap(EKey::Right); CHECK(B.On() == "Cambiar ratones"); B.Tap(EKey::Accept);
		CHECK(B.U.InLobby() && B.U.Room.Humans() == 1 && !B.U.Room.CanStart());
		B.U.LobbyKey(KeysA, EKey::Back); B.Frame(); CHECK(B.On() == "Con amigos");
	}
	// carrera: vistas, sala, pausa y final
	{
		for (int N = 1; N <= 4; ++N) // las vistas no se pisan y con dos o cuatro llenan la pantalla
		{
			float Sum = 0;
			for (int A = 0; A < N; ++A)
			{
				const Area P = SplitArea(N, A);
				Sum += P.W * P.H;
				CHECK(P.X >= 0 && P.Y >= 0 && P.X + P.W <= 1 && P.Y + P.H <= 1);
				for (int B = A + 1; B < N; ++B) { const Area Q = SplitArea(N, B); CHECK(P.X + P.W <= Q.X || Q.X + Q.W <= P.X || P.Y + P.H <= Q.Y || Q.Y + Q.H <= P.Y); }
			}
			CHECK(std::fabs(Sum - (N == 3 ? 0.75f : 1.f)) < 1e-6f);
		}
		Bench B(Letters);
		B.F.Mode(EMode::Menu); B.U.Open(EScreen::Friends); B.Frame();
		B.U.LobbyKey(5, EKey::Accept); B.U.LobbyKey(5, EKey::Accept); B.Frame(); CHECK(B.U.Room.CanStart()); // en la Plaza juega la máquina
		B.U.LobbyKey(5, EKey::Down); B.Frame(); CHECK(!B.U.Room.CanStart());                                // en la carrera, no
		B.F.Log.clear(); B.U.LobbyKey(5, EKey::Accept); CHECK(B.F.Log.empty());
		B.U.LobbyKey(KeysB, EKey::Accept); B.U.LobbyKey(KeysB, EKey::Accept); B.Frame(); B.U.LobbyKey(5, EKey::Accept); CHECK(B.F.Log == "carrera2en11 ");
		{
			B.U.LobbyKey(KeysB, EKey::Back); B.U.LobbyKey(KeysB, EKey::Back); B.U.LobbyKey(5, EKey::Back); B.U.LobbyKey(5, EKey::Back); // salen los dos y entra quien queda, en otro puesto
			B.F.Mode(EMode::Menu); B.F.M.Race.bActive = false; B.F.M.bRaceBots = true; B.U.Open(EScreen::Friends); B.Frame();
			B.U.LobbyKey(5, EKey::Accept); B.U.LobbyKey(KeysB, EKey::Accept); B.U.LobbyKey(5, EKey::Back); B.U.LobbyKey(KeysB, EKey::Accept); B.Frame();
			CHECK(B.U.Room.Seats[1].Device == KeysB && B.U.Room.CanStart()); // una persona sola, contra la máquina
			B.F.Log.clear(); B.U.LobbyKey(KeysB, EKey::Accept);
			CHECK(B.F.Log == "carrera4en11 " && B.F.Last.size() == 4 && B.F.Last[0].Device == KeysB && B.F.Last[0].State != Seat::EState::Free && B.F.Last[1].State == Seat::EState::Free);
			B.F.M.bRaceBots = false; B.F.Mode(EMode::Menu); B.U.Open(EScreen::Friends); B.Frame();
			B.U.LobbyKey(5, EKey::Accept); B.U.LobbyKey(5, EKey::Accept); B.U.LobbyKey(KeysB, EKey::Accept); B.U.LobbyKey(KeysB, EKey::Accept); B.Frame(); B.U.LobbyKey(5, EKey::Accept);
		}
		B.Race(2); B.Frame();
		B.F.Mode(EMode::Pause); B.Frame(); CHECK(B.U.Labels().size() >= 4 && std::count(B.U.Labels().begin(), B.U.Labels().end(), "Elegir otro lugar") == 0);
		B.Tap(EKey::Down); B.F.Log.clear(); B.F.Clicks = B.F.Rematches = 0; B.Tap(EKey::Accept); CHECK(B.F.Log == "revancha "); CHECK(B.F.Rematches == 0 && B.F.Clicks == 1); // en la pausa, el clic de siempre
		B.F.M.Race.bDone = true; B.F.Mode(EMode::End); B.Frame(); CHECK(B.On() == "Revancha");
		B.F.Clicks = B.F.Rematches = 0; B.Tap(EKey::Accept); CHECK(B.F.Rematches == 1 && B.F.Clicks == 0); B.F.Mode(EMode::End); B.Frame();
		B.Tap(EKey::Right); B.Tap(EKey::Accept);
		CHECK(B.U.InLobby() && B.U.Room.Humans() == 2); B.Frame();
		B.U.LobbyKey(5, EKey::Accept); B.U.LobbyKey(KeysB, EKey::Accept); B.U.LobbyKey(9, EKey::Down); B.Frame(); B.F.Log.clear(); B.U.LobbyKey(5, EKey::Accept); CHECK(B.F.Log == "carrera2en15 "); // recuerda la carrera y pasa al otro lugar
		B.F.Mode(EMode::Menu); B.F.M.Race.bActive = false; B.U.Open(EScreen::Friends); B.Frame(); B.U.LobbyKey(9, EKey::Down); B.Frame(); CHECK(B.U.Room.bBots); // da la vuelta hasta la Plaza
		B.U.LobbyKey(9, EKey::Up); B.F.M.Levels.resize(1); B.Frame(); CHECK(B.U.Room.bBots); // sin lugares para correr no se ofrece
		B.U.LobbyKey(9, EKey::Down); B.Frame(); CHECK(B.U.Room.bBots);
	}
	{
		Bench B(Letters); // con mouse
		B.F.Mode(EMode::Menu); B.U.Open(EScreen::Friends); B.Frame();
		const float R = W / 2 + 848;
		const auto Press = [&](float X, float Y) { const bool bIt = B.U.PointerDown(X, Y); B.U.PointerUp(X, Y); B.Frame(); return bIt; };
		CHECK(Press(R - 200, 60) && !B.U.Room.bBots && Press(R - 25, 124) && Press(R - 700, 60) && B.U.Room.bBots);
	}
	// mouse
	{
		Bench B(Letters);
		B.F.Mode(EMode::Menu); B.Frame(); B.Click("Ajustes"); CHECK(B.U.Screen() == EScreen::Settings); B.Tap(EKey::Next);
		B.U.PointerMove(W / 2 + 200, 253); B.U.PointerDown(W / 2 + 200, 253); B.U.PointerUp(W / 2 + 200, 253); CHECK(std::fabs(B.F.M.Volume[0] - 0.9) < 1e-9);
		CHECK(!B.U.PointerDown(3, 3));
		B.U.Open(EScreen::Places); B.Frame(); B.U.PointerDown(60, 400); B.U.PointerUp(60, 400); B.Frame(); CHECK(B.On() == "La cueva");
		B.U.PointerDown(W / 2, 400); B.U.PointerUp(500, 5); CHECK(B.F.M.Mode == EMode::Menu); // soltar fuera no elige
		B.U.PointerDown(W / 2, 400); B.U.PointerUp(W / 2, 400); CHECK(B.F.Log == "nivel10 ");
	}
	// quien nunca terminó un lugar: «Jugar» lo lleva derecho a la cueva, con ratón, teclado o mando y en los dos idiomas
	for (int Tongue = 0; Tongue < 2; ++Tongue)
	{
		Bench B(Letters); B.F.Speak(Tongue);
		for (Level& L : B.F.M.Levels) L.Best = -1;
		B.F.M.LevelIndex = 0; B.F.M.bNewcomer = true; B.F.Mode(EMode::Menu); B.Frame();
		bool bSays = false;
		for (const Cmd& C : B.U.Draw(B.F.M, W, H, 1.0)) bSays |= C.Kind == ECmd::Text && C.S == (Tongue ? "Start with The Cave" : "Empieza por La cueva");
		CHECK(bSays); B.Prefix = Tongue ? "en_nuevo_" : "nuevo_"; B.Shot("menu");
		B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log.find("nivel10 ") != std::string::npos);
		B.F.M.bNewcomer = false; B.F.M.Levels[0].Best = 60; B.F.Mode(EMode::End); B.Frame(); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log.find("nivel11 ") != std::string::npos); // al terminarla, París
		B.F.Mode(EMode::Menu); B.Frame(); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log.find("nivel") == std::string::npos); // ya jugó: la lista
	}
	// el consejo de teclas se apaga al cruzar la meta, también en la cueva y también el de equilibrio
	{
		Bench B(Letters); Model& M = B.F.M;
		for (Level& Each : M.Levels) Each.Best = -1;
		const auto Says = [&](EText Id) { for (const Cmd& C : B.U.Draw(M, W, H, 0.02)) if (C.Kind == ECmd::Text && C.S == B.F.Text(Id)) return true; return false; };
		B.F.Mode(EMode::Play); B.Frame(); CHECK(Says(EText::TipRoll)); M.bDone = true; CHECK(!Says(EText::TipRoll)); M.bDone = false;
		M.bMeter = true; M.Lean = .9; CHECK(Says(EText::TipRight)); M.bDone = true; CHECK(!Says(EText::TipRight)); M.bDone = false;
		M.Lean = 0; M.bLessons = true; M.Lesson = "frenar"; B.Frame(); CHECK(Says(EText::LessonBrake)); M.bDone = true; CHECK(!Says(EText::LessonBrake));
	}
	// demo
	for (const bool bStore : {true, false})
	{
		Bench B(Letters); Model& M = B.F.M; B.Demo(bStore);
		const auto Has = [&](const std::string& Name) { return std::count(B.U.Labels().begin(), B.U.Labels().end(), Name) > 0; };
		B.F.Mode(EMode::Menu); B.Frame(); B.U.Open(EScreen::Places); B.Frame(); CHECK(B.On() == "París");
		for (int I = 0; I < 8; ++I) // ningún lugar cerrado se puede abrir, ni con teclas ni con el mouse
		{
			B.Tap(EKey::Right); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log == (bStore ? "tienda " : "") && M.Mode == EMode::Menu);
			B.F.Log.clear(); B.U.PointerDown(W / 2, 400); B.U.PointerUp(W / 2, 400); B.Frame(); CHECK(B.F.Log == (bStore ? "tienda " : "") && M.Mode == EMode::Menu);
			CHECK(!Has("Jugar") && Has("Añadir a deseados") == bStore);
		}
		CHECK(B.On() == "El puerto de los cerros");
		B.U.Open(EScreen::Places); B.Frame(); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log == "nivel11 ");
		// sala: solo la carrera en París, con teclas, mando o mouse
		B.F.Mode(EMode::Menu); B.U.Open(EScreen::Friends); CHECK(B.U.Room.bBots); B.Frame();
		for (const EKey K : {EKey::Down, EKey::Up, EKey::Up}) { B.U.LobbyKey(3, K); B.Frame(); }
		B.U.PointerDown(W / 2 + 148, 60); B.U.PointerUp(W / 2 + 148, 60); B.Frame(); CHECK(!Has("Plaza Mayor") && !Has("Cambiar juego"));
		B.F.Log.clear(); for (int I = 0; I < 3; ++I) { B.U.LobbyKey(3, EKey::Accept); B.Frame(); } CHECK(B.F.Log == "carrera4en11 ");
		// tras la primera carrera, al ir al menú, la despedida una vez por sesión; la revancha nunca pasa por ella
		for (int Round = 0; Round < 2; ++Round)
		{
			B.Race(2); M.Race.bDone = true; B.F.Mode(EMode::End); B.Frame(); CHECK(B.On() == "Revancha");
			B.F.Log.clear(); B.Tap(EKey::Right); B.Tap(EKey::Right); CHECK(B.On() == "Menú principal"); B.Tap(EKey::Accept);
			if (Round == 0) { CHECK(B.F.Log.empty() && B.On() == (bStore ? "Añadir a deseados" : "Lugares")); B.Tap(EKey::Back); }
			CHECK(B.F.Log == "menu " && M.Mode == EMode::Menu && B.U.Screen() == EScreen::Menu);
		}
		// cueva: sigue París. París: resultado y después la despedida, siempre
		M.LevelIndex = 0; B.F.Mode(EMode::End); B.Frame(); CHECK(B.On() == "Siguiente lugar"); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log == "nivel11 ");
		M.LevelIndex = 1;
		for (const EKey K : {EKey::Accept, EKey::Back})
		{
			B.F.Mode(EMode::End); B.Frame(); CHECK(B.On() == "Seguir" && !Has("Siguiente lugar")); B.F.Log.clear(); B.Tap(K); CHECK(B.F.Log.empty() && M.Mode == EMode::End);
			CHECK(Has("Añadir a deseados") == bStore && Has("Lugares") && Has("Menú principal"));
			if (bStore) { B.Tap(EKey::Accept); CHECK(B.F.Log == "tienda " && M.Mode == EMode::End); B.Tap(EKey::Right); }
			CHECK(B.On() == "Lugares"); B.Tap(EKey::Accept); CHECK(M.Mode == EMode::Menu && B.U.Screen() == EScreen::Places);
		}
		B.F.Mode(EMode::End); B.Frame(); B.Tap(EKey::Right); B.F.Log.clear(); B.Tap(EKey::Accept); CHECK(B.F.Log == "repetir ");
	}
	{ Bench B(Letters); B.Polish(); CHECK(B.F.Missing.empty()); }
	{ Bench B(Letters); B.F.Speak(1); B.Prefix = "en_"; B.Polish(); CHECK(B.F.Missing.empty()); }
	{ Bench B(Letters); B.F.bLong = true; B.F.Speak(0); B.Prefix = "largo_"; B.Polish(); }
	{ Bench B(Letters); B.DemoShots(); CHECK(B.F.Missing.empty()); }
	{ Bench B(Letters); B.F.Speak(1); B.Prefix = "en_"; B.DemoShots(); CHECK(B.F.Missing.empty()); }
	{ Bench B(Letters); B.F.bLong = true; B.F.Speak(0); B.Prefix = "largo_"; B.DemoShots(); }
	W = 1280 * 1.5f; H = 1200; { Bench B(Letters); B.Prefix = "alto_"; B.DemoShots(); } W = 1920; H = 1080;
	// un solo lugar, sin amigos: así saldría hoy
	{
		Bench B(Letters); B.F.M.Levels = {B.F.M.Levels[1]}; B.F.M.LevelIndex = 0; B.F.M.bFriends = false; B.F.M.Levels[0].Best = -1; B.F.M.Levels[0].Bits = 0; B.F.M.Mice.pop_back(); B.Prefix = "hoy_";
		B.F.Mode(EMode::Menu); B.Shot("menu"); B.U.Open(EScreen::Places); B.Shot("lugares"); B.Tap(EKey::Right); CHECK(B.On() == "París");
		B.F.M.BitsTotal = 13; B.F.M.Time = 95; B.F.Mode(EMode::End); B.Shot("meta"); CHECK(B.On() == "Repetir");
		B.F.Mode(EMode::Play); B.F.M.Time = 3; B.F.M.bMeter = true; B.Shot("partida");
	}
	{ Bench B(Letters); B.AllShots(); for (auto& E : B.F.Missing) std::printf("falta letra U+%04X\n", E.first); CHECK(B.F.Missing.empty()); }
	{ Bench B(Letters); B.F.bLong = true; B.Prefix = "largo_"; B.AllShots(); }
	for (int Each = 1; Each < Table.Count(); ++Each) { Bench B(Letters); B.F.Speak(Each); B.Prefix = Table.Code(Each) + "_"; B.AllShots(); if (Each > 1) { B.Polish(); B.DemoShots(); } CHECK(B.F.Missing.empty()); for (auto& E : B.F.Missing) std::printf("falta letra U+%04X\n", E.first); }
	{ Bench B(Letters); B.F.bLong = true; B.F.Speak(1); B.Prefix = "enlargo_"; B.AllShots(); }
	{ Bench B(Letters); B.F.bWide = true; B.F.Speak(0); B.Prefix = "cjk_"; B.AllShots(); }
	for (int Each = 2; Each < Table.Count(); ++Each) { W = 1920; H = 1200; Bench B(Letters); B.F.Speak(Each); B.Prefix = "alto" + Table.Code(Each) + "_"; B.AllShots(); H = 1080; }
	W = 2520; { Bench B(Letters); B.Prefix = "ancho_"; B.AllShots(); }
	W = 1920; H = 1200; { Bench B(Letters); B.Prefix = "alto_"; B.AllShots(); }
	std::printf("%d comprobaciones, %d fallas\n", Total, Bad);
	return Bad ? 1 : 0;
}
