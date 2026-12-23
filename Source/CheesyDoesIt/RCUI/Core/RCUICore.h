// Interfaz de Cheesy Does It. C++ puro, sin nada de Unreal: se compila, se prueba y se fotografía fuera del motor (ver Tests/).
// Cada cuadro recibe un Model y entrega una lista de dibujos (Cmd). SRCRoot la pinta con Slate y le pasa las teclas.
// Medidas en píxeles de una pantalla de 1920x1080; en pantallas más anchas o altas crece el lienzo, no los textos.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace rcui
{
	enum class EText : int
	{
#define RCT(Id, Text) Id,
#include "RCUITexts.inl"
#undef RCT
		Count
	};

	struct Vec2 { float X = 0, Y = 0; };
	struct Vec3 { double X = 0, Y = 0, Z = 0; };

	enum class EFont { Title, Bold, Text };   // Chango, Rubik 700, Rubik 500
	enum class ECmd { Box, Image, Text, Line };

	struct Cmd
	{
		ECmd Kind = ECmd::Box;
		float X = 0, Y = 0, W = 0, H = 0;       // texto: caja medida; línea: caja que la contiene
		float Radius = 0;                       // Box
		uint32_t Rgb = 0xffffff;
		float A = 1;
		std::string S;                          // texto en UTF-8 o nombre de la textura
		EFont Font = EFont::Text;
		float Size = 0, Outline = 0;            // píxeles
		std::vector<Vec2> Points;               // Line
		float Thick = 0;
		float Angle = 0, PivotX = 0, PivotY = 0; // grados, sentido horario, alrededor de un punto del lienzo
		int Layer = 0;
	};

	enum class EKey { None, Up, Down, Left, Right, Accept, Back, Tab, Alt, Prev, Next, Start };
	enum class EMode { Menu, Play, Pause, End };
	enum class EScreen { Menu, Places, Garage, Friends, Settings };

	struct Level
	{
		std::string Id, Name, Text;
		int GameIndex = 0, Grade = 1;
		double Best = -1;                       // segundos; negativo si no hay
		double Gold = 0, Silver = 0, Bronze = 0; // 0 = sin medallas
		int Bits = 0, BitsTotal = 0;            // el mejor resultado guardado
		bool bRace = false;                     // se puede correr entre amigos
	};
	struct Wheel { std::string Name, Hint; double Speed = 0, Jump = 0, Balance = 0; };

	struct DuelPlayer
	{
		std::string Name;
		int Points = 0;
		bool bPin = false;                      // dibujar su número sobre el ratón
		Vec2 Pin;                               // fracción de la pantalla
		bool bDouble = false;                   // su próximo punto vale doble
	};
	struct DuelView
	{
		bool bActive = false, bDone = false;
		int Target = 5, Winner = -1;
		std::vector<DuelPlayer> Players;
	};

	// ---------- carrera de 2 a 4 en el mismo lugar ----------
	struct Area { float X = 0, Y = 0, W = 1, H = 1; };
	// La parte de la pantalla de cada vista, en fracciones: el juego coloca ahí su cámara y la interfaz su marcador.
	// Dos: una al lado de la otra. Tres y cuatro: en cruz; con tres, la número 3 (la cuarta) es para el recorrido.
	Area SplitArea(int Count, int Index);

	struct RacePin { int Player = 0; Vec2 At; };
	struct RacePlayer
	{
		std::string Name;
		int Device = 0;                         // KeysA, KeysB, Machine o mando: decide qué teclas de equilibrio se dibujan: Q y E, N y M, LB y RB
		int Place = 0;                          // 0 = va primero
		double At = 0;                          // avance, 0 a 1
		double Finish = -1;                     // tiempo de llegada; negativo si no ha llegado
		Vec3 Spot;                              // dónde está, para el recorrido
		bool bRetry = false;                    // está tumbado o atascado: recordarle la tecla para volver al último control
		double Lifted = 0;                      // segundos que quedan del aviso de que reapareció más adelante
		// lo que sigue va en fracciones de su propia vista
		bool bMeter = false;
		double Lean = 0, Charge = -1;
		Vec2 Mouse{0.5f, 0.62f}, Ring;
		std::vector<RacePin> Pins;              // los rivales que se ven
		std::string Message;
		double MessageOpacity = 0, Fade = 0;
	};
	struct RaceView
	{
		bool bActive = false, bDone = false;
		int Views = 0;                          // personas con vista propia: los primeros de Players; 0 = todos
		std::string Where;                      // nombre del lugar
		double T = 0;                           // negativo en la cuenta atrás
		double Left = -1, LastCall = 30;        // lo que queda tras la primera llegada (negativo si nadie llegó) y cuánto se da
		std::vector<Vec3> Route;                // salida, controles y meta
		std::vector<RacePlayer> Players;
	};

	struct Model
	{
		EMode Mode = EMode::Menu;
		bool bPad = false;                      // lo último que se tocó fue un mando
		// partida
		double Time = 0, Progress = 0, PreviousBest = -1;
		std::vector<double> Checks;             // lugar de cada control en la barra, 0 a 1
		int Falls = 0, Bits = 0, BitsTotal = 0;
		bool bRecord = false, bRolling = false, bTurning = false, bJumped = false;
		double Lean = 0;                        // Phi / LeanLimit(): positivo cae a la derecha
		bool bMeter = false;                    // el ratón está sobre la rueda y se puede proyectar
		Vec2 Mouse{0.5f, 0.62f}, Ring;          // fracciones de la pantalla
		double Charge = -1;                     // negativo = sin anillo
		bool bLessons = false;                  // el lugar enseña a jugar: sus avisos sustituyen a los generales
		std::string Lesson;                     // "rodar", "girar", "equilibrio", "frenar", "saltar", "cargar", "todo" o vacío
		std::string Message;
		double MessageOpacity = 0, Fade = 0;
		// catálogo y guardado
		std::vector<Level> Levels;
		int LevelIndex = 0, WheelIndex = 0, MouseIndex = 0; // LevelIndex es posición en Levels
		bool bNewcomer = false;                 // nunca terminó un lugar: «Jugar» va derecho a Levels[LevelIndex]
		std::vector<Wheel> Wheels;
		std::vector<std::string> Mice;
		bool bEasy = true, bShake = true, bHints = true;
		int Meter = 0;                          // 0 automático, 1 siempre, 2 nunca
		double Volume[3] = {1, 1, 1};           // general, música, efectos
		std::string Graphics[4];                // pantalla, resolución, calidad, sincronía
		// idioma
		int Languages = 1;                      // con uno solo no se ofrece elegir
		std::string Language, Decimal = ",", Folder; // nombre a la vista, separador, y carpeta de los dibujos con texto («en/»; vacía en español)
		// con amigos
		bool bFriends = false, bBots = false;   // existe el modo; hay máquina para los puestos vacíos
		int FriendsTarget = 5;
		DuelView Duel;
		bool bRaceBots = false;                 // la máquina sabe correr; sin ella hacen falta dos personas
		RaceView Race;
	};

	struct Seat
	{
		enum class EState { Free, Picking, Ready };
		EState State = EState::Free;
		int Device = 0;                         // KeysA, KeysB o el número interno del mando
		int Mouse = 0;
	};
	constexpr int KeysA = -1, KeysB = -2;       // teclado: A, D y Espacio; flechas y Enter
	constexpr int Machine = -100;               // en la carrera: corre la máquina

	// Sala de «Con amigos». Entrar, elegir ratón, listo, empezar.
	struct Lobby
	{
		Seat Seats[4];
		int Mice = 4;
		bool bBots = false;
		enum class EResult { None, Changed, Start, Exit };

		void Reset(int InMice, bool bInBots);
		int Find(int Device) const;
		int Humans() const;
		bool CanStart() const;
		void Turn(int Seat, int Dir);
		EResult Press(int Device, EKey Key);
		void Unready();                         // al volver de una partida: siguen dentro y vuelven a elegir
		std::vector<Seat> Line() const;         // quienes juegan; la máquina va como Free con su ratón
	private:
		bool Taken(int Mouse, int Except) const;
	};

	// Lo que la interfaz pide al juego
	struct Host
	{
		virtual ~Host() = default;
		virtual std::string Text(EText Id) const = 0;
		virtual Vec2 Measure(EFont Font, float Size, const std::string& S) const = 0;
		virtual void Sound() {}
		virtual void PlayLevel(int GameIndex) {}
		virtual void Resume() {}
		virtual void LastCheck() {}
		virtual void StartOver() {}
		virtual void ToMenu() {}
		virtual void Quit() {}
		virtual void SetWheel(int Index) {}
		virtual void SetMouse(int Index) {}
		virtual void SetEasy(bool bEasy) {}
		virtual void SetMeter(int Value) {}
		virtual void SetShake(bool bOn) {}
		virtual void SetHints(bool bOn) {}
		virtual void ChangeLanguage(int Dir) {}
		virtual void ChangeVolume(int Which, int Step) {}
		virtual void ReadGraphics() {}
		virtual void ChangeGraphics(int Which, int Step) {}
		virtual void ApplyGraphics() {}
		virtual void StartFriends(const std::vector<Seat>& Line) {}
		virtual void StartRace(const std::vector<Seat>& Line, int GameIndex) {}
		virtual void Rematch() {}               // otra vez lo mismo, partida o carrera
		virtual void TurnCamera(double Pixels) {}
	};

	// ---------- cuentas sueltas ----------
	std::string Time(double Seconds);                         // 0:58.32
	std::string Seconds(double Value, const std::string& Decimal = ","); // 6,32
	std::vector<std::string> Pieces(const std::string& S);    // dónde se puede cortar un párrafo
	std::string Fill(std::string Pattern, const std::vector<std::string>& Args); // {0} {1}
	int Medal(const Level& L, double Time);                   // 0 nada, 1 bronce, 2 plata, 3 oro
	const char* Art(const std::string& LevelId);              // dibujo de un nivel: "cielo2" usa "cielo"
	bool Known(const std::string& LevelId, EText& Name, EText& Text, int& Grade, int& Order);
	// Recorrido: salida, controles y meta. Check = último control pasado, -1 si ninguno.
	double Progress(const std::vector<Vec3>& Route, int Check, const Vec3& At);
	std::vector<double> CheckMarks(const std::vector<Vec3>& Route);

	class UI
	{
	public:
		explicit UI(Host& InHost) : H(&InHost) {}

		const std::vector<Cmd>& Draw(const Model& InModel, float Width, float Height, double Dt); // medidas del lienzo
		void Enter(EMode Mode);                 // el juego cambió de modo
		void Open(EScreen To);

		bool KeyDown(EKey Key, bool bRepeat);
		bool KeyUp(EKey Key);
		bool LobbyKey(int Device, EKey Key);    // solo en la sala; las teclas llegan con su dispositivo
		void PointerMove(float X, float Y);
		bool PointerDown(float X, float Y);     // falso si no había nada debajo
		void PointerUp(float X, float Y);

		EScreen Screen() const { return Now; }
		bool InLobby() const { return M.Mode == EMode::Menu && Now == EScreen::Friends; }
		double MenuFraction() const;            // parte del ancho que tapa la interfaz, para correr la cámara
		int Focus() const { return Focused; }
		const std::vector<std::string>& Labels() const { return Names; } // para las pruebas
		Lobby Room;

	private:
		struct Item
		{
			float X, Y, W, H;
			int Row;
			std::function<void()> Act;
			std::function<void(int)> Adjust;
			bool bFocus;                        // falso: solo se puede pulsar con el mouse
		};
		struct Hint { std::string Key, Pad, Text; std::function<void()> Act; };

		// dibujo
		Cmd& Push(ECmd Kind, float X, float Y, float W, float Hh, uint32_t Rgb, float A);
		void Box(float X, float Y, float W, float Hh, float R, uint32_t Rgb, float A = 1);
		void Image(const std::string& Name, float X, float Y, float W, float Hh, float A = 1, uint32_t Tint = 0xffffff);
		float Str(const std::string& S, float X, float CenterY, EFont Font, float Size, uint32_t Rgb, int Align = 0, float MaxW = 0, float Outline = 0, float A = 1);
		float Para(const std::string& S, float X, float Top, float W, EFont Font, float Size, uint32_t Rgb);
		float Digits(const std::string& S, float X, float CenterY, float Size, uint32_t Rgb, float Outline = 0);
		void Line(const std::vector<Vec2>& Points, float Thick, uint32_t Rgb, float A = 1, bool bRound = true);
		void Arc(float CX, float CY, float R, float From, float To, float Thick, uint32_t Rgb, float A = 1, bool bRound = true);
		void Wedges(float CX, float CY, float Size, int Grade);
		void Paper(float X, float Y, float W, float Hh);
		float KeyCap(const std::string& Key, const std::string& Pad, float X, float CenterY);
		void Footer(const std::vector<Hint>& Hints);
		void Layers();

		// piezas
		int Add(float X, float Y, float W, float Hh, int Row, std::function<void()> Act, std::function<void(int)> Adjust = nullptr, bool bFocus = true, const std::string& Name = "");
		bool On(int Index) const { return Index == Focused; }
		void MenuItem(float& Y, const std::string& Label, const std::string& Small, bool bBig, std::function<void()> Act);
		void Button(float X, float Y, float W, float Hh, const std::string& Label, bool bMain, int Row, std::function<void()> Act);
		void Row(float X, float& Y, float W, const std::string& Label, const std::string& Small, const std::string& Value, double Bar, std::function<void(int)> Adjust, std::function<void()> Act = nullptr);

		// pantallas
		void DrawMenu();
		void DrawPlaces();
		void DrawCard(const Level& L, float X, float Y, bool bRight);
		void DrawGarage();
		void DrawFriends();
		void DrawSettings();
		void DrawHud(double Dt);
		void DrawMeter(double Dt);
		void Meter(double& Show, bool bSees, double Lean, float CX, float CY, float Scale, const std::string& Left, const std::string& Right, bool bRound, double Dt);
		void Ring(float CX, float CY, double Charge);
		void DrawTip();
		void DrawDuel();
		void DrawDuelEnd();
		struct Score { int Player; std::string Place, Name, Value; };
		void DrawScores(const std::string& Title, const std::vector<Score>& Rows);
		void Tag(int Player, float CX, float CY, float Size);
		void DrawRace(double Dt);
		void DrawRaceView(int Player, float X, float Y, float InW, float InH, double Dt);
		void RaceKeys(const RacePlayer& P, float CX, float CenterY, float MaxW, bool bLean);
		void DrawRaceMap(float X, float Y, float InW, float InH);
		void DrawRaceEnd();
		void DrawGames(float Right);
		std::string PlaceName(int Rank) const;
		bool Together() const { return M.Duel.bActive || M.Race.bActive; }
		std::vector<int> Races() const;         // posiciones en Levels donde se puede correr
		void DrawPause();
		void DrawEnd();

		int Page() const;
		void Fire(int Index);
		void MoveFocus(int DX, int DY);
		void GoBack();
		void StartLobby();
		std::string T(EText Id) const { return H->Text(Id); }
		std::string T(EText Id, const std::vector<std::string>& Args) const { return Fill(H->Text(Id), Args); }

		Host* H;
		Model M;
		float W = 1920, Hh = 1080;
		std::vector<Cmd> Out;
		std::vector<Item> Items;
		std::vector<std::string> Names;
		EScreen Now = EScreen::Menu;
		EScreen Return = EScreen::Menu;
		int Tab = 0, Focused = 0, LastPage = -1, Place = 0, Want = -1;
		int PressPage = -1, PressItem = -1;
		bool bPointerPress = false, bDragging = false;
		float DragX = 0, PX = -1, PY = -1;
		float Angle = 0, PivotX = 0, PivotY = 0;
		int Game = 0;                           // «Con amigos»: 0 la Plaza; desde 1, la carrera en Races()[Game - 1]
		double RaceMeter[4] = {};
		double MeterShow = 0, RollTime = 0;
		int Learned = 0, LeanTips = 0;           // consejos ya aprendidos en esta sesión
		bool bLeaning = false;
	};
}
