#include "RCUI/Core/RCUICore.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace rcui
{
	namespace
	{
		constexpr uint32_t Wine = 0x3b0f16, Wax = 0xa3201c, Wax2 = 0x7d1512, Cheese = 0xffc637, CheeseShade = 0xa8660c, Cream = 0xfff3d6,
			Sea = 0x1f8a8c, SeaText = 0x14696d, Danger = 0xff4d36, Brown = 0x6d3a26, Sand = 0xf1dcae, Rail = 0xdcc08a, White = 0xffffff;
		constexpr uint32_t PlayerColor[4] = {0x24b3b8, 0xef5340, 0xffc637, 0xa978f0};
		constexpr float Side = 112;             // margen lateral
		constexpr float Pi = 3.14159265f;

		float Clamp01(double V) { return static_cast<float>(std::min(1.0, std::max(0.0, V))); }

		struct Place { const char* Id; EText Name, Text; int Grade; };
		// en el orden en que se juegan
		const Place Catalog[] = {
			{"cueva", EText::CuevaName, EText::CuevaText, 1},
			{"paris", EText::ParisName, EText::ParisText, 2},
			{"abuela", EText::AbuelaName, EText::AbuelaText, 2},
			{"relojero", EText::RelojeroName, EText::RelojeroText, 3},
			{"japon", EText::JaponName, EText::JaponText, 2},
			{"puerto", EText::PuertoName, EText::PuertoText, 2},
			{"cielo1", EText::Cielo1Name, EText::Cielo1Text, 3},
			{"china", EText::ChinaName, EText::ChinaText, 3},
			{"cielo2", EText::Cielo2Name, EText::Cielo2Text, 4},
			{"cielo3", EText::Cielo3Name, EText::Cielo3Text, 5},
			{"noche", EText::NocheName, EText::NocheText, 5},
		};
		const char* const MedalArt[] = {"", "Medalla_bronce", "Medalla_plata", "Medalla_oro"};
		EText GradeName(int Grade) { return static_cast<EText>(static_cast<int>(EText::Grade1) + std::min(5, std::max(1, Grade)) - 1); }
		EText GradeHint(int Grade) { return static_cast<EText>(static_cast<int>(EText::Level1) + std::min(5, std::max(1, Grade)) - 1); }
	}

	// ---------- cuentas sueltas ----------
	std::string Time(double Value)
	{
		const long Cents = static_cast<long>(std::floor(std::max(0.0, Value) * 100 + 1e-6));
		char Text[32];
		std::snprintf(Text, sizeof(Text), "%ld:%02ld.%02ld", Cents / 6000, Cents / 100 % 60, Cents % 100);
		return Text;
	}

	std::string Seconds(double Value, const std::string& Decimal)
	{
		char Text[32];
		std::snprintf(Text, sizeof(Text), "%.2f", Value);
		std::string S = Text;
		if (const size_t Dot = S.find('.'); Dot != std::string::npos) S.replace(Dot, 1, Decimal);
		return S;
	}

	std::string Fill(std::string Pattern, const std::vector<std::string>& Args)
	{
		std::string Result;
		for (size_t At = 0; At < Pattern.size(); ++At)
		{
			if (Pattern[At] == '{' && At + 2 < Pattern.size() && Pattern[At + 2] == '}' && Pattern[At + 1] >= '0' && Pattern[At + 1] <= '9')
			{
				const size_t Index = static_cast<size_t>(Pattern[At + 1] - '0');
				if (Index < Args.size()) Result += Args[Index];
				At += 2;
			}
			else Result += Pattern[At];
		}
		return Result;
	}

	int Medal(const Level& L, double Value)
	{
		if (Value < 0) return 0;
		return L.Gold > 0 && Value <= L.Gold ? 3 : L.Silver > 0 && Value <= L.Silver ? 2 : L.Bronze > 0 && Value <= L.Bronze ? 1 : 0;
	}

	// Trozos que no se parten al cambiar de línea, cada uno con su espacio final. En japonés y chino, letra por letra:
	// la puntuación de cierre nunca empieza una línea y la de apertura nunca la termina.
	std::vector<std::string> Pieces(const std::string& S)
	{
		static const std::string Closing = "、。，．：；！？）」』】〉》…ー々ぁぃぅぇぉっゃゅょァィゥェォッャュョ％", Opening = "（「『【〈《";
		std::vector<std::string> Out;
		std::string Word;
		bool bWideBefore = false, bOpenBefore = false;
		for (size_t At = 0; At < S.size();)
		{
			const unsigned char First = static_cast<unsigned char>(S[At]);
			const size_t Bytes = First >= 0xF0 ? 4 : First >= 0xE0 ? 3 : First >= 0xC0 ? 2 : 1;
			const std::string Letter = S.substr(At, Bytes);
			At += Bytes;
			const bool bWide = Bytes == 4 || (Bytes == 3 && First >= 0xE3);
			const bool bCloses = Bytes == 3 && Closing.find(Letter) != std::string::npos;
			const bool bCut = !Word.empty() && !bOpenBefore && !bCloses && ((bWide || bWideBefore) || Word.back() == ' ');
			if (bCut && Letter != " ")
			{
				Out.push_back(Word);
				Word.clear();
			}
			Word += Letter;
			bWideBefore = bWide;
			bOpenBefore = Bytes == 3 && Opening.find(Letter) != std::string::npos;
		}
		if (!Word.empty()) Out.push_back(Word);
		return Out;
	}

	static const Place* FindPlace(const std::string& Id)
	{
		for (const Place& P : Catalog)
		{
			if (Id == P.Id) return &P;
		}
		std::string Base = Id; // «paris2» se presenta como «paris»
		while (!Base.empty() && Base.back() >= '0' && Base.back() <= '9') Base.pop_back();
		for (const Place& P : Catalog)
		{
			if (Base == P.Id) return &P;
		}
		return nullptr;
	}

	const char* Art(const std::string& LevelId)
	{
		const Place* P = FindPlace(LevelId);
		return P ? P->Id : "cueva";
	}

	bool Known(const std::string& LevelId, EText& Name, EText& Text, int& Grade, int& Order)
	{
		const Place* P = FindPlace(LevelId);
		if (!P) return false;
		Name = P->Name;
		Text = P->Text;
		Grade = P->Grade;
		Order = static_cast<int>(P - Catalog);
		return true;
	}

	static double Span(const Vec3& A, const Vec3& B)
	{
		return std::sqrt((B.X - A.X) * (B.X - A.X) + (B.Y - A.Y) * (B.Y - A.Y) + (B.Z - A.Z) * (B.Z - A.Z));
	}

	double Progress(const std::vector<Vec3>& Route, int Check, const Vec3& At)
	{
		if (Route.size() < 2) return 0;
		const size_t From = static_cast<size_t>(std::min(std::max(0, Check + 1), static_cast<int>(Route.size()) - 2));
		double Total = 0, Before = 0;
		for (size_t Index = 0; Index + 1 < Route.size(); ++Index)
		{
			if (Index == From) Before = Total;
			Total += Span(Route[Index], Route[Index + 1]);
		}
		const Vec3 &A = Route[From], &B = Route[From + 1];
		const double Length = Span(A, B);
		if (Total <= 0 || Length <= 0) return 0;
		const double Along = ((At.X - A.X) * (B.X - A.X) + (At.Y - A.Y) * (B.Y - A.Y) + (At.Z - A.Z) * (B.Z - A.Z)) / Length;
		return (Before + std::min(Length, std::max(0.0, Along))) / Total;
	}

	std::vector<double> CheckMarks(const std::vector<Vec3>& Route)
	{
		std::vector<double> Marks;
		double Total = 0;
		for (size_t Index = 0; Index + 1 < Route.size(); ++Index)
		{
			Total += Span(Route[Index], Route[Index + 1]);
			if (Index + 2 < Route.size()) Marks.push_back(Total);
		}
		for (double& Mark : Marks) Mark = Total > 0 ? Mark / Total : 0;
		return Marks;
	}

	// ---------- sala ----------
	void Lobby::Reset(int InMice, bool bInBots)
	{
		for (int Index = 0; Index < 4; ++Index)
		{
			Seats[Index] = Seat();
			Seats[Index].Mouse = InMice > 0 ? Index % InMice : 0;
		}
		Mice = std::max(1, InMice);
		bBots = bInBots;
	}

	int Lobby::Find(int Device) const
	{
		for (int Index = 0; Index < 4; ++Index)
		{
			if (Seats[Index].State != Seat::EState::Free && Seats[Index].Device == Device) return Index;
		}
		return -1;
	}

	int Lobby::Humans() const
	{
		int Count = 0;
		for (const Seat& S : Seats) Count += S.State != Seat::EState::Free ? 1 : 0;
		return Count;
	}

	bool Lobby::CanStart() const
	{
		for (const Seat& S : Seats)
		{
			if (S.State == Seat::EState::Picking) return false;
		}
		return Humans() >= (bBots ? 1 : 2);
	}

	bool Lobby::Taken(int Mouse, int Except) const
	{
		for (int Index = 0; Index < 4; ++Index)
		{
			if (Index != Except && Seats[Index].State != Seat::EState::Free && Seats[Index].Mouse == Mouse) return true;
		}
		return false;
	}

	void Lobby::Turn(int SeatIndex, int Dir)
	{
		Seat& S = Seats[SeatIndex];
		if (S.State != Seat::EState::Picking) return;
		for (int Try = 1; Try <= Mice; ++Try)
		{
			const int Next = ((S.Mouse + Dir * Try) % Mice + Mice) % Mice;
			if (!Taken(Next, SeatIndex) || Try == Mice)
			{
				S.Mouse = Next;
				return;
			}
		}
	}

	Lobby::EResult Lobby::Press(int Device, EKey Key)
	{
		const int Index = Find(Device);
		if (Key == EKey::Accept || Key == EKey::Start)
		{
			if (Index < 0)
			{
				for (int Free = 0; Free < 4; ++Free)
				{
					Seat& S = Seats[Free];
					if (S.State != Seat::EState::Free) continue;
					S.State = Seat::EState::Picking;
					S.Device = Device;
					for (int Try = 0; Try < Mice && Taken(S.Mouse, Free); ++Try) S.Mouse = (S.Mouse + 1) % Mice;
					return EResult::Changed;
				}
				return EResult::None;
			}
			if (Seats[Index].State == Seat::EState::Picking)
			{
				Seats[Index].State = Seat::EState::Ready;
				return EResult::Changed;
			}
			return CanStart() ? EResult::Start : EResult::None;
		}
		if (Key == EKey::Back)
		{
			if (Index < 0) return EResult::Exit;
			Seats[Index].State = Seats[Index].State == Seat::EState::Ready ? Seat::EState::Picking : Seat::EState::Free;
			return EResult::Changed;
		}
		if ((Key == EKey::Left || Key == EKey::Right) && Index >= 0 && Seats[Index].State == Seat::EState::Picking)
		{
			Turn(Index, Key == EKey::Left ? -1 : 1);
			return EResult::Changed;
		}
		return EResult::None;
	}

	void Lobby::Unready()
	{
		for (Seat& S : Seats)
		{
			if (S.State == Seat::EState::Ready) S.State = Seat::EState::Picking;
		}
	}

	std::vector<Seat> Lobby::Line() const
	{
		std::vector<Seat> Result;
		std::vector<int> Used;
		for (const Seat& S : Seats)
		{
			if (S.State != Seat::EState::Free) Used.push_back(S.Mouse);
		}
		for (const Seat& S : Seats)
		{
			if (S.State != Seat::EState::Free) Result.push_back(S);
			else if (bBots)
			{
				Seat Bot;
				Bot.Mouse = S.Mouse;
				for (int Try = 0; Try < Mice && std::count(Used.begin(), Used.end(), Bot.Mouse); ++Try) Bot.Mouse = (Bot.Mouse + 1) % Mice;
				Used.push_back(Bot.Mouse);
				Result.push_back(Bot);
			}
		}
		return Result;
	}

	// ---------- dibujo ----------
	Cmd& UI::Push(ECmd Kind, float X, float Y, float InW, float InH, uint32_t Rgb, float A)
	{
		Cmd C;
		C.Kind = Kind;
		C.X = X;
		C.Y = Y;
		C.W = InW;
		C.H = InH;
		C.Rgb = Rgb;
		C.A = A;
		C.Angle = Angle;
		C.PivotX = PivotX;
		C.PivotY = PivotY;
		Out.push_back(C);
		return Out.back();
	}

	void UI::Box(float X, float Y, float InW, float InH, float R, uint32_t Rgb, float A)
	{
		if (InW > 0 && InH > 0 && A > 0) Push(ECmd::Box, X, Y, InW, InH, Rgb, A).Radius = std::min(R, std::min(InW, InH) / 2);
	}

	void UI::Image(const std::string& Name, float X, float Y, float InW, float InH, float A, uint32_t Tint)
	{
		Push(ECmd::Image, X, Y, InW, InH, Tint, A).S = Name;
	}

	// Una línea de texto. Align: 0 empieza en X, 1 centrado en X, 2 termina en X. Si no cabe en MaxW se achica.
	float UI::Str(const std::string& S, float X, float CenterY, EFont Font, float Size, uint32_t Rgb, int Align, float MaxW, float Outline, float A)
	{
		if (S.empty() || A <= 0) return 0;
		Vec2 Is = H->Measure(Font, Size, S);
		if (MaxW > 0 && Is.X > MaxW)
		{
			Size = std::max(12.f, std::floor(Size * MaxW / Is.X));
			Is = H->Measure(Font, Size, S);
		}
		Cmd& C = Push(ECmd::Text, X - Is.X * 0.5f * static_cast<float>(Align), CenterY - Is.Y / 2, Is.X, Is.Y, Rgb, A);
		C.S = S;
		C.Font = Font;
		C.Size = Size;
		C.Outline = Outline;
		return Is.X;
	}

	// Párrafo con saltos de línea. Devuelve el alto.
	float UI::Para(const std::string& S, float X, float Top, float InW, EFont Font, float Size, uint32_t Rgb)
	{
		const float Step = Size * 1.35f;
		float Y = Top;
		std::string Current;
		for (const std::string& Word : Pieces(S))
		{
			std::string Longer = Current + Word, Seen = Longer;
			while (!Seen.empty() && Seen.back() == ' ') Seen.pop_back();
			if (!Current.empty() && H->Measure(Font, Size, Seen).X > InW)
			{
				while (Current.back() == ' ') Current.pop_back();
				Str(Current, X, Y + Step / 2, Font, Size, Rgb, 0, InW);
				Y += Step;
				Current = Word;
			}
			else Current = Longer;
		}
		while (!Current.empty() && Current.back() == ' ') Current.pop_back();
		Str(Current, X, Y + Step / 2, Font, Size, Rgb, 0, InW);
		return Y + Step - Top;
	}

	// Cada cifra en su casilla: la hora no tiembla aunque la letra no tenga cifras de igual ancho
	float UI::Digits(const std::string& S, float X, float CenterY, float Size, uint32_t Rgb, float Outline)
	{
		const float First = X;
		for (const char Letter : S)
		{
			const float Cell = Size * (Letter >= '0' && Letter <= '9' ? 0.66f : 0.3f);
			Str(std::string(1, Letter), X + Cell / 2, CenterY, EFont::Bold, Size, Rgb, 1, 0, Outline);
			X += Cell;
		}
		return X - First;
	}

	void UI::Line(const std::vector<Vec2>& Points, float Thick, uint32_t Rgb, float A, bool bRound)
	{
		if (Points.size() < 2 || A <= 0) return;
		float X0 = Points[0].X, X1 = X0, Y0 = Points[0].Y, Y1 = Y0;
		for (const Vec2& P : Points)
		{
			X0 = std::min(X0, P.X);
			X1 = std::max(X1, P.X);
			Y0 = std::min(Y0, P.Y);
			Y1 = std::max(Y1, P.Y);
		}
		const float Half = Thick / 2;
		Cmd& C = Push(ECmd::Line, X0 - Half, Y0 - Half, X1 - X0 + Thick, Y1 - Y0 + Thick, Rgb, A);
		C.Points = Points;
		C.Thick = Thick;
		if (bRound && A >= 1) // con transparencia las puntas se verían dobles
		{
			for (const Vec2& P : {Points.front(), Points.back()}) Box(P.X - Half, P.Y - Half, Thick, Thick, Half, Rgb, A);
		}
	}

	// Grados: 0 a la derecha, 90 abajo
	void UI::Arc(float CX, float CY, float R, float From, float To, float Thick, uint32_t Rgb, float A, bool bRound)
	{
		const int Count = std::max(2, static_cast<int>(std::ceil(std::fabs(To - From) / 4)));
		std::vector<Vec2> Points;
		for (int Index = 0; Index <= Count; ++Index)
		{
			const float At = (From + (To - From) * static_cast<float>(Index) / static_cast<float>(Count)) * Pi / 180;
			Points.push_back({CX + R * std::cos(At), CY + R * std::sin(At)});
		}
		Line(Points, Thick, Rgb, A, bRound);
	}

	// Queso en cinco porciones: las llenas dicen la dificultad
	void UI::Wedges(float CX, float CY, float Size, int Grade)
	{
		Image("Dificultad_" + std::to_string(std::min(5, std::max(1, Grade))), CX - Size / 2, CY - Size / 2, Size, Size);
	}

	void UI::Paper(float X, float Y, float InW, float InH)
	{
		Box(X, Y, InW, InH, 34, Cream);
		Box(X + 11, Y + 11, InW - 22, InH - 22, 25, Wax);
		Box(X + 14, Y + 14, InW - 28, InH - 28, 22, Cream);
	}

	float UI::KeyCap(const std::string& Key, const std::string& Pad, float X, float CenterY)
	{
		const std::string& S = M.bPad ? Pad : Key;
		if (S == "DPAD" || S == "UD" || S == "LR") // dibujadas: las letras del juego no traen flechas
		{
			const float Wide = S == "DPAD" ? 40.f : 64.f, C = X + Wide / 2;
			if (S == "DPAD")
			{
				Box(C - 19, CenterY - 7, 38, 14, 4, Cream);
				Box(C - 7, CenterY - 19, 14, 38, 4, Cream);
				return Wide;
			}
			Box(X, CenterY - 16, Wide, 40, 9, 0xc9a96b);
			Box(X, CenterY - 20, Wide, 40, 9, Cream);
			for (const float Dir : {-1.f, 1.f})
			{
				const float A = C + Dir * 13;
				if (S == "LR") Line({{A - Dir * 4, CenterY - 7}, {A + Dir * 4, CenterY}, {A - Dir * 4, CenterY + 7}}, 4, Wine);
				else Line({{A - 7, CenterY - Dir * 4}, {A, CenterY + Dir * 4}, {A + 7, CenterY - Dir * 4}}, 4, Wine);
			}
			return Wide;
		}
		const float Text = H->Measure(EFont::Bold, 21, S).X, Wide = M.bPad && S.size() < 3 ? std::max(40.f, Text + 14) : std::max(40.f, Text + 22);
		const float R = M.bPad ? 20.f : 9.f;
		Box(X, CenterY - 16, Wide, 40, R, 0xc9a96b);
		Box(X, CenterY - 20, Wide, 40, R, Cream);
		Str(S, X + Wide / 2, CenterY, EFont::Bold, 21, Wine, 1);
		return Wide;
	}

	void UI::Footer(const std::vector<Hint>& Hints)
	{
		float X = Side;
		const float Y = Hh - 64;
		for (const Hint& Each : Hints)
		{
			const float First = X;
			X += KeyCap(Each.Key, Each.Pad, X, Y) + 10;
			X += Str(Each.Text, X, Y, EFont::Text, 24, Cream, 0, 0, 0);
			if (Each.Act) Add(First - 8, Y - 30, X - First + 16, 60, -1, Each.Act, nullptr, false, Each.Text);
			X += 36;
		}
	}

	// Lo que no se pisa comparte capa, para que Slate lo junte en menos llamadas de dibujo
	void UI::Layers()
	{
		struct Rect { float X0, Y0, X1, Y1; };
		std::vector<Rect> Rects;
		Rects.reserve(Out.size());
		for (size_t Index = 0; Index < Out.size(); ++Index)
		{
			Cmd& C = Out[Index];
			Rect R{C.X - C.Outline, C.Y - C.Outline, C.X + C.W + C.Outline, C.Y + C.H + C.Outline};
			if (C.Angle != 0) // caja holgada alrededor de la figura girada
			{
				const float CX = C.X + C.W / 2 - C.PivotX, CY = C.Y + C.H / 2 - C.PivotY, Cos = std::cos(C.Angle * Pi / 180), Sin = std::sin(C.Angle * Pi / 180);
				const float X = C.PivotX + CX * Cos - CY * Sin, Y = C.PivotY + CX * Sin + CY * Cos;
				const float HalfW = (C.W * std::fabs(Cos) + C.H * std::fabs(Sin)) / 2, HalfH = (C.W * std::fabs(Sin) + C.H * std::fabs(Cos)) / 2;
				R = {X - HalfW, Y - HalfH, X + HalfW, Y + HalfH};
			}
			C.Layer = 0;
			for (size_t Under = 0; Under < Index; ++Under)
			{
				const Rect& Other = Rects[Under];
				if (Out[Under].Layer >= C.Layer && R.X0 < Other.X1 && Other.X0 < R.X1 && R.Y0 < Other.Y1 && Other.Y0 < R.Y1) C.Layer = Out[Under].Layer + 1;
			}
			Rects.push_back(R);
		}
	}

	// ---------- piezas ----------
	int UI::Add(float X, float Y, float InW, float InH, int InRow, std::function<void()> Act, std::function<void(int)> Adjust, bool bFocus, const std::string& Name)
	{
		Items.push_back({X, Y, InW, InH, InRow, std::move(Act), std::move(Adjust), bFocus});
		Names.push_back(Name);
		return static_cast<int>(Items.size()) - 1;
	}

	void UI::MenuItem(float& Y, const std::string& Label, const std::string& Small, bool bBig, std::function<void()> Act)
	{
		const float Tall = bBig ? (Small.empty() ? 74.f : 105.f) : 62.f;
		const int Index = Add(88, Y, 600, Tall, static_cast<int>(Items.size()), std::move(Act), nullptr, true, Label);
		if (On(Index))
		{
			Box(88, Y + 7, 600, Tall, 22, CheeseShade);
			Box(88, Y, 600, Tall, 22, Cheese);
		}
		const uint32_t Ink = On(Index) ? Wine : Cream;
		Str(Label, 116, Y + (Small.empty() ? Tall / 2 : 38), EFont::Bold, bBig ? 42.f : 33.f, Ink, 0, 544);
		if (!Small.empty()) Str(Small, 116, Y + 78, EFont::Text, 24, Ink, 0, 544);
		Y += Tall + 8;
	}

	void UI::Button(float X, float Y, float InW, float InH, const std::string& Label, bool bMain, int InRow, std::function<void()> Act)
	{
		const bool bOn = On(Add(X, Y, InW, InH, InRow, std::move(Act), nullptr, true, Label));
		if (bOn) Box(X, Y + 7, InW, InH, 18, CheeseShade);
		Box(X, Y, InW, InH, 18, bOn ? Cheese : bMain ? Wax : Sand);
		Str(Label, X + InW / 2, Y + InH / 2, EFont::Bold, bMain ? 32.f : 28.f, bOn || !bMain ? Wine : Cream, 1, InW - 32);
	}

	void UI::Row(float X, float& Y, float InW, const std::string& Label, const std::string& Small, const std::string& Value, double Bar, std::function<void(int)> Adjust, std::function<void()> Act)
	{
		const float Tall = Small.empty() ? 62.f : 88.f, Middle = Y + Tall / 2, Right = X + InW - 26;
		const bool bArrows = static_cast<bool>(Adjust);
		const bool bOn = On(Add(X, Y, InW, Tall, static_cast<int>(Items.size()), std::move(Act), std::move(Adjust), true, Label));
		if (bOn) Box(X, Y, InW, Tall, 18, Cheese);
		const float LabelW = InW - 26 - (bArrows ? 380 : 40);
		Str(Label, X + 26, Small.empty() ? Middle : Y + 30, EFont::Bold, 29, Wine, 0, LabelW);
		if (!Small.empty()) Str(Small, X + 26, Y + 64, EFont::Text, 22, bOn ? Wine : Brown, 0, LabelW);
		if (Bar >= 0)
		{
			Box(Right - 412, Middle - 10, 300, 20, 10, Rail);
			if (Bar > 0) Box(Right - 412, Middle - 10, std::max(20.f, 300 * Clamp01(Bar)), 20, 10, Sea);
			Str(Value, Right, Middle, EFont::Bold, 29, Wine, 2);
		}
		else if (bArrows)
		{
			Str("<", Right - 308, Middle, EFont::Bold, 29, Wine, 1);
			Str(Value, Right - 158, Middle, EFont::Bold, 29, Wine, 1, 268);
			Str(">", Right - 8, Middle, EFont::Bold, 29, Wine, 1);
		}
		Y += Tall + 8;
	}

	// ---------- menú ----------
	void UI::DrawMenu()
	{
		Image("Velo", 0, 0, W * 0.56f, Hh);
		Image("Logo", 104, 80, 740, 292);
		float Y = 432;
		const Level* L = M.Levels.empty() ? nullptr : &M.Levels[static_cast<size_t>(M.LevelIndex)];
		MenuItem(Y, T(EText::Play), !L ? "" : L->Best >= 0 ? T(EText::PlayHint, {L->Name, Time(L->Best)}) : T(EText::PlayFirst, {L->Name}), true, [this]()
		{
			if (M.bNewcomer && !M.Levels.empty()) H->PlayLevel(M.Levels[static_cast<size_t>(M.LevelIndex)].GameIndex);
			else Open(EScreen::Places);
		});
		if (M.bFriends) MenuItem(Y, T(EText::Friends), T(EText::FriendsHint), true, [this]() { Open(EScreen::Friends); });
		MenuItem(Y, T(EText::Garage), "", false, [this]() { Open(EScreen::Garage); });
		MenuItem(Y, T(EText::Settings), "", false, [this]() { Open(EScreen::Settings); });
		MenuItem(Y, T(EText::Quit), "", false, [this]() { H->Quit(); });
		Footer({{"UD", "DPAD", T(EText::Move), nullptr}, {T(EText::KeyEnter), "A", T(EText::Choose), nullptr}});
	}

	// ---------- lugares ----------
	void UI::DrawCard(const Level& L, float X, float Y, bool bRight)
	{
		Angle = bRight ? 4.f : -4.f;
		PivotX = X + 260;
		PivotY = Y + 214;
		Box(X, Y, 520, 428, 20, Cream);
		Image(std::string("FotoS_") + Art(L.Id), X + 20, Y + 20, 480, 280);
		const float TextX = bRight ? X + 100 : X + 420;
		Str(L.Name, TextX, Y + 336, EFont::Title, 28, Wax2, bRight ? 0 : 2, 300);
		const std::string Grade = T(EText::DifficultyShort, {std::to_string(L.Grade), T(GradeName(L.Grade))});
		const float Wide = Str(Grade, TextX + (bRight ? 62.f : 0.f), Y + 386, EFont::Text, 26, Wine, bRight ? 0 : 2, 300);
		Wedges(bRight ? TextX + 25 : TextX - Wide - 38, Y + 386, 50, L.Grade);
		Angle = 0;
	}

	void UI::DrawPlaces()
	{
		Image("Fondo", 0, 0, W, Hh);
		Str(T(EText::WhereTo), Side, 100, EFont::Title, 62, Cheese);
		const int Count = static_cast<int>(M.Levels.size());
		if (Count > 0)
		{
			// la fila de etiquetas manda: su foco es el lugar que se ve en la postal
			const float Pitch = std::min(182.f, (W - 2 * Side) / static_cast<float>(Count)), CenterY = Hh - 222;
			const float First = W / 2 - Pitch * static_cast<float>(Count - 1) / 2;
			const auto Go = [this]() { H->PlayLevel(M.Levels[static_cast<size_t>(Place)].GameIndex); };
			for (int Index = 0; Index < Count; ++Index) Add(First + Pitch * static_cast<float>(Index) - Pitch / 2, CenterY - 98, Pitch, 196, 0, Go, nullptr, true, M.Levels[static_cast<size_t>(Index)].Name);
			Place = std::min(Count - 1, std::max(0, Focused));
			const Level& L = M.Levels[static_cast<size_t>(Place)];

			int Got = 0, All = 0;
			for (const Level& Each : M.Levels)
			{
				Got += Each.Bits;
				All += Each.BitsTotal;
			}
			if (All > 0)
			{
				Box(W - Side - 240, 62, 240, 66, 18, Wine);
				Image("Quesito", W - Side - 214, 75, 46, 40);
				Str(T(EText::BitsOf, {std::to_string(Got), std::to_string(All)}), W - Side - 154, 95, EFont::Bold, 30, Cream, 0, 140);
			}

			const float X = W / 2 - 600, Y = 158;
			if (Place > 0) DrawCard(M.Levels[static_cast<size_t>(Place) - 1], X - 480, 214, false);
			if (Place + 1 < Count) DrawCard(M.Levels[static_cast<size_t>(Place) + 1], X + 1160, 214, true);
			if (Place > 0) Add(0, 214, X - 9, 428, -1, [this]() { Want = Place - 1; }, nullptr, false, "anterior");
			if (Place + 1 < Count) Add(X + 1209, 214, W - X - 1209, 428, -1, [this]() { Want = Place + 1; }, nullptr, false, "siguiente");
			Add(X, Y, 1200, 556, -1, Go, nullptr, false, "postal");

			Box(X - 9, Y - 9, 1218, 574, 29, Cheese);
			Box(X, Y, 1200, 556, 20, Cream);
			Image(std::string("Foto_") + Art(L.Id), X + 20, Y + 20, 690, 516);
			const float TX = X + 744, TW = 420;
			float TY = Y + 124;
			const float Long = H->Measure(EFont::Title, 44, L.Name).X;
			if (Long > 285) TY = Y + 168; // los nombres largos empiezan bajo la etiqueta redonda, que si no los tapa
			if (Long > 520) TY += Para(L.Name, TX, TY, TW, EFont::Title, 36, Wax2) + 8;
			else
			{
				Str(L.Name, TX, TY + 24, EFont::Title, 44, Wax2, 0, TW);
				TY += 56;
			}
			TY += Para(L.Text, TX, TY, TW, EFont::Text, 26, Wine) + 14;
			Wedges(TX + 25, TY + 36, 50, L.Grade);
			Str(T(EText::Difficulty, {std::to_string(L.Grade)}), TX + 64, TY + 18, EFont::Bold, 27, Wine, 0, TW - 64);
			Str(T(GradeName(L.Grade)) + ", " + T(GradeHint(L.Grade)), TX + 64, TY + 54, EFont::Text, 27, Wine, 0, TW - 64);
			TY += 96;
			const auto Mark = [&](float At, const std::string& Label, const std::string& Value, bool bTime)
			{
				Str(Label, At, TY + 12, EFont::Text, 22, Brown, 0, At > TX + 100 && At < TX + 200 ? 108.f : 146.f);
				if (bTime) Digits(Value, At, TY + 46, 34, Wine);
				else Str(Value, At, TY + 46, EFont::Bold, 34, Wine, 0, 110);
			};
			if (L.Best >= 0) Mark(TX, T(EText::YourBest), Time(L.Best), true);
			else Str(T(EText::NoBest), TX, TY + 28, EFont::Text, 26, Brown, 0, 150);
			if (L.BitsTotal > 0) Mark(TX + 162, T(EText::Bits), std::to_string(L.Bits) + "/" + std::to_string(L.BitsTotal), false);
			if (L.Gold > 0) Mark(TX + 278, T(EText::Gold), Time(L.Gold), true);
			if (const int Won = Medal(L, L.Best)) Image(MedalArt[Won], X + 596, Y + 440, 138, 138);
			Angle = 9;
			PivotX = X + 1151;
			PivotY = Y + 51;
			Image(M.Folder + "Etiqueta_" + Art(L.Id), PivotX - 113, PivotY - 113, 226, 226);
			Angle = 0;

			for (float Dot = First - 100; Dot <= W - First + 100; Dot += 14) Box(Dot, CenterY - 3, 6, 6, 3, Cheese, 0.75f);
			for (int Index = 0; Index < Count; ++Index)
			{
				const Level& Each = M.Levels[static_cast<size_t>(Index)];
				const float CX = First + Pitch * static_cast<float>(Index), Size = Index == Place ? std::min(186.f, Pitch + 10) : std::min(146.f, Pitch - 24);
				if (Index == Place) Box(CX - Size / 2 - 9, CenterY - Size / 2 - 9, Size + 18, Size + 18, Size, Cheese);
				Image(M.Folder + "Etiqueta_" + Art(Each.Id), CX - Size / 2, CenterY - Size / 2, Size, Size);
				if (const int Won = Medal(Each, Each.Best)) Image(MedalArt[Won], CX + Size / 2 - 48, CenterY + Size / 2 - 54, 54, 54);
			}
		}
		std::vector<Hint> Hints;
		if (Count > 1) Hints.push_back({"LR", "DPAD", T(EText::ChangePlace), nullptr});
		Hints.push_back({T(EText::KeyEnter), "A", T(EText::Play), [this]() { Fire(Focused); }});
		Hints.push_back({T(EText::KeyTab), "Y", T(M.bEasy ? EText::BalanceEasy : EText::BalanceReal), [this]() { H->SetEasy(!M.bEasy); }});
		Hints.push_back({T(EText::KeyEsc), "B", T(EText::Back), [this]() { GoBack(); }});
		Footer(Hints);
	}

	// ---------- rueda y ratón ----------
	void UI::DrawGarage()
	{
		Image("Velo", 0, 0, W * 0.62f, Hh);
		Str(T(EText::Garage), Side, 136, EFont::Title, 76, Cream, 0, 860);
		Str(T(EText::Mouse), Side, 244, EFont::Title, 32, Cream);
		for (int Index = 0; Index < static_cast<int>(M.Mice.size()) && Index < 4; ++Index)
		{
			const float X = Side + 196 * static_cast<float>(Index), Y = 280;
			const bool bOn = On(Add(X, Y, 178, 234, 0, [this, Index]() { H->SetMouse(Index); }, nullptr, true, M.Mice[static_cast<size_t>(Index)])), bMine = Index == M.MouseIndex;
			Box(X - (bOn ? 9 : 5), Y - (bOn ? 9 : 5), bOn ? 196 : 188, bOn ? 252 : 244, bOn ? 26 : 22, bOn ? Cheese : Cream);
			Box(X, Y, 178, 234, 17, bMine ? Wax : Cream);
			Image("Raton_" + std::to_string(Index), X, Y, 178, 178);
			Str(M.Mice[static_cast<size_t>(Index)], X + 89, Y + 206, EFont::Bold, 28, bMine ? Cream : Wine, 1, 160);
		}
		Str(T(EText::Wheel), Side, 572, EFont::Title, 32, Cream);
		if (!M.Wheels.empty())
		{
			const int Count = static_cast<int>(M.Wheels.size());
			const rcui::Wheel& Is = M.Wheels[static_cast<size_t>(M.WheelIndex)];
			const auto Turn = [this, Count](int Dir) { H->SetWheel(((M.WheelIndex + Dir) % Count + Count) % Count); };
			const bool bOn = On(Add(Side, 606, 780, 98, 1, nullptr, Turn, true, T(EText::Wheel)));
			if (bOn) Box(Side, 613, 780, 98, 18, CheeseShade);
			Box(Side, 606, 780, 98, 18, bOn ? Cheese : Wine, bOn ? 1 : 0.8f);
			const uint32_t Ink = bOn ? Wine : Cream;
			Str(Is.Name, Side + 28, 638, EFont::Bold, 29, Ink, 0, 480);
			Str(Is.Hint, Side + 28, 674, EFont::Text, 22, Ink, 0, 480);
			Str("<", Side + 566, 655, EFont::Bold, 29, Ink, 1);
			Str(T(EText::CountOf, {std::to_string(M.WheelIndex + 1), std::to_string(Count)}), Side + 654, 655, EFont::Bold, 29, Ink, 1, 130);
			Str(">", Side + 742, 655, EFont::Bold, 29, Ink, 1);
			// las barras comparan las ruedas entre sí: la peor llega a 30 %, la mejor a 100 %
			const auto Bar = [this, &Is](double rcui::Wheel::*Field)
			{
				double Low = 1e9, Top = -1e9;
				for (const rcui::Wheel& Each : M.Wheels)
				{
					Low = std::min(Low, Each.*Field);
					Top = std::max(Top, Each.*Field);
				}
				return Top > Low ? 0.3 + 0.7 * (Is.*Field - Low) / (Top - Low) : 1.0;
			};
			float Y = 750;
			for (const auto& Each : {std::make_pair(EText::Speed, Bar(&rcui::Wheel::Speed)), std::make_pair(EText::Jump, Bar(&rcui::Wheel::Jump)), std::make_pair(EText::Balance, Bar(&rcui::Wheel::Balance))})
			{
				Str(T(Each.first), Side + 28, Y, EFont::Text, 26, Cream, 0, 190);
				Box(Side + 252, Y - 10, 500, 20, 10, Cream, 0.25f);
				Box(Side + 252, Y - 10, 500 * Clamp01(Each.second), 20, 10, Cheese);
				Y += 51;
			}
		}
		Footer({{"LR", "DPAD", T(EText::Change), nullptr}, {T(EText::KeyEnter), "A", T(EText::Choose), nullptr}, {T(EText::KeyEsc), "B", T(EText::Back), [this]() { GoBack(); }}});
	}

	// ---------- con amigos ----------
	std::vector<int> UI::Races() const
	{
		std::vector<int> Result;
		for (size_t Index = 0; Index < M.Levels.size(); ++Index)
		{
			if (M.Levels[Index].bRace) Result.push_back(static_cast<int>(Index));
		}
		return Result;
	}

	void UI::StartLobby()
	{
		const std::vector<int> Where = Races();
		H->Sound();
		std::vector<Seat> Line = Room.Line();
		// en la carrera, las personas delante: solo ellas tienen vista
		std::stable_partition(Line.begin(), Line.end(), [](const Seat& S) { return S.State != Seat::EState::Free; });
		if (Game > 0 && Game <= static_cast<int>(Where.size())) H->StartRace(Line, M.Levels[static_cast<size_t>(Where[static_cast<size_t>(Game) - 1])].GameIndex);
		else H->StartFriends(Room.Line());
	}

	// Las dos formas de jugar juntos, arriba a la derecha de la sala
	void UI::DrawGames(float Right)
	{
		const std::vector<int> Where = Races();
		const int Count = static_cast<int>(Where.size());
		const auto Turn = [this, Count](int To) { Game = (To % (Count + 1) + Count + 1) % (Count + 1); H->Sound(); };
		const Level& Race = M.Levels[static_cast<size_t>(Where[static_cast<size_t>(std::max(1, Game)) - 1])];
		for (int Card = 0; Card < 2; ++Card)
		{
			const float X = Right - 948 + 484 * static_cast<float>(Card), Y = 42;
			const bool bOn = (Game > 0) == (Card > 0);
			const std::string Label = T(Card ? EText::RaceName : EText::PlazaName);
			Add(X, Y, 464, 116, -1, [this, Card]() { if ((Game > 0) != (Card > 0)) { Game = Card; H->Sound(); } }, nullptr, false, Label);
			if (bOn) Box(X - 6, Y - 6, 476, 128, 28, Cheese);
			Box(X, Y, 464, 116, 22, bOn ? Cream : Wine, bOn ? 1 : 0.85f);
			Image(M.Folder + "Etiqueta_" + (Card ? Art(Race.Id) : "madrid"), X + 14, Y + 8, 100, 100, bOn ? 1 : 0.6f);
			Str(Label, X + 130, Y + 38, EFont::Title, 32, bOn ? Wax2 : Cream, 0, 316);
			const bool bTurn = Card && bOn && Count > 1;
			Str(Card ? Race.Name : T(EText::PlazaHint), X + (bTurn ? 168.f : 130.f), Y + 82, EFont::Bold, 26, bOn ? Wine : Cream, 0, bTurn ? 240.f : 316.f);
			if (!bTurn) continue;
			Str("<", X + 142, Y + 82, EFont::Bold, 34, Wine, 1);
			Str(">", X + 436, Y + 82, EFont::Bold, 34, Wine, 1);
			Add(X + 120, Y + 58, 46, 54, -1, [this, Turn, Count]() { Turn(Game > 1 ? Game - 1 : Count); }, nullptr, false, "lugar-");
			Add(X + 412, Y + 58, 48, 54, -1, [this, Turn, Count]() { Turn(Game < Count ? Game + 1 : 1); }, nullptr, false, "lugar+");
		}
	}

	void UI::DrawFriends()
	{
		Box(0, 0, W, Hh, 0, Wine, 0.8f);
		const float Left = W / 2 - 848;
		const int Tracks = static_cast<int>(Races().size());
		Game = std::min(Game, Tracks);
		const bool bRace = Game > 0, bBots = bRace ? M.bRaceBots : M.bBots;
		Room.bBots = bBots;
		Str(T(EText::Friends), Left, 108, EFont::Title, 76, Cream, 0, Tracks > 0 ? 720.f : 1696.f);
		Str(bRace ? T(EText::RaceRules, {std::to_string(static_cast<int>(M.Race.LastCall))}) : T(EText::FriendsRules, {std::to_string(M.FriendsTarget)}), Left, 210, EFont::Text, 30, Cream, 0, 1696);
		if (Tracks > 0) DrawGames(Left + 1696);
		int Pads = 0;
		for (int Index = 0; Index < 4; ++Index)
		{
			const Seat& S = Room.Seats[Index];
			const bool bFree = S.State == Seat::EState::Free;
			const float X = Left + 433.33f * static_cast<float>(Index), Y = 262;
			Box(X, Y, 396, 560, 30, PlayerColor[Index], bFree ? 0.55f : 1);
			Box(X + 8, Y + 8, 380, 544, 22, bFree ? Wine : Cream);
			Image("RatonG_" + std::to_string(S.Mouse), X + 8, Y + 8, 380, 330, bFree ? 0.35f : 1);
			Box(X + 24, Y + 358, 46, 46, 23, PlayerColor[Index]);
			Str(std::to_string(Index + 1), X + 47, Y + 381, EFont::Bold, 28, 0x1c0a08, 1);
			const uint32_t Ink = bFree ? Cream : Wine;
			if (S.State == Seat::EState::Picking)
			{
				Str("<", X + 34, Y + 172, EFont::Bold, 46, Wine, 1);
				Str(">", X + 362, Y + 172, EFont::Bold, 46, Wine, 1);
				Add(X, Y, 80, 340, -1, [this, Index]() { Room.Turn(Index, -1); }, nullptr, false, "raton-");
				Add(X + 316, Y, 80, 340, -1, [this, Index]() { Room.Turn(Index, 1); }, nullptr, false, "raton+");
			}
			if (!bFree || bBots) Str(S.Mouse < static_cast<int>(M.Mice.size()) ? M.Mice[static_cast<size_t>(S.Mouse)] : "", X + 84, Y + 381, EFont::Title, 36, Ink, 0, 296);
			if (!bFree && S.Device >= 0) ++Pads;
			Para(bFree ? T(EText::SeatFree) : S.Device == KeysA ? T(EText::SeatKeysA) : S.Device == KeysB ? T(EText::SeatKeysB) : T(EText::SeatPad, {std::to_string(Pads)}), X + 32, Y + 416, 336, EFont::Text, 24, Ink);
			const EText Status = bFree ? (bBots ? EText::SeatBot : EText::SeatEmpty) : S.State == Seat::EState::Ready ? EText::SeatReady : EText::SeatPicking;
			Str(T(Status), X + 32, Y + 512, EFont::Bold, 28, bFree ? Cream : S.State == Seat::EState::Ready ? SeaText : Wax2, 0, 336);
		}
		const bool bGo = Room.CanStart();
		if (bGo)
		{
			Add(W / 2 - 300, 860, 600, 84, 0, [this]() { StartLobby(); }, nullptr, false, T(EText::Start));
			Box(W / 2 - 300, 867, 600, 84, 18, CheeseShade);
			Box(W / 2 - 300, 860, 600, 84, 18, Cheese);
			Str(T(EText::Start), W / 2, 902, EFont::Bold, 36, Wine, 1, 560);
		}
		else if (Room.Humans() < 2 && !bBots) Str(T(EText::NeedTwo), W / 2, 902, EFont::Bold, 32, Cream, 1, 1696);
		std::vector<Hint> Hints = {{T(EText::KeySpace), "A", T(bGo ? EText::Start : EText::Ready), nullptr}, {"LR", "DPAD", T(EText::ChangeMouse), nullptr}};
		if (Tracks > 0) Hints.push_back({"UD", "DPAD", T(EText::ChangeGame), [this, Tracks]() { Game = (Game + 1) % (Tracks + 1); }});
		Hints.push_back({T(EText::KeyEsc), "B", T(EText::Back), [this]() { Open(EScreen::Menu); }});
		Footer(Hints);
	}

	// ---------- ajustes ----------
	void UI::DrawSettings()
	{
		Box(0, 0, W, Hh, 0, Wine, 0.55f);
		const float X = W / 2 - 650, IX = X + 44, IW = 1212;
		const int Rows[4] = {(M.Mode == EMode::Pause ? 3 : 4) + (M.Languages > 1 ? 1 : 0), 3, 5, 8};
		Paper(X, 80, 1300, 180 + static_cast<float>(Rows[Tab]) * 72 + (Tab == 0 ? 60.f : Tab == 2 ? 58.f : Tab == 3 ? 24.f : 0.f));
		Str(T(EText::Settings), X + 52, 154, EFont::Title, 54, Wax, 0, 330);
		float Y = 222;
		if (Tab == 1)
		{
			for (int Which = 0; Which < 3; ++Which)
			{
				const int Percent = static_cast<int>(std::lround(M.Volume[Which] * 100));
				Row(IX, Y, IW, T(static_cast<EText>(static_cast<int>(EText::VolumeAll) + Which)), "", T(EText::Percent, {std::to_string(Percent)}), M.Volume[Which], [this, Which](int Dir) { H->ChangeVolume(Which, Dir); });
			}
		}
		else if (Tab == 2)
		{
			const EText Labels[4] = {EText::Window, EText::Resolution, EText::Quality, EText::VSync};
			for (int Which = 0; Which < 4; ++Which) Row(IX, Y, IW, T(Labels[Which]), Which == 3 ? T(EText::VSyncHint) : "", M.Graphics[Which], -1, [this, Which](int Dir) { H->ChangeGraphics(Which, Dir); });
			Row(IX, Y, IW, T(EText::Apply), T(EText::ApplyHint), "", -1, nullptr, [this]() { H->ApplyGraphics(); });
		}
		else if (Tab == 3)
		{
			// con amigos, una columna más: la otra mitad del teclado
			const float First = M.bFriends ? 565.f : 730.f, Second = 815, Last = M.bFriends ? 1070.f : 1040.f, Wide = M.bFriends ? 236.f : 290.f;
			Str(T(EText::Keyboard), IX + First, Y + 14, EFont::Bold, 24, Brown, 1, Wide);
			if (M.bFriends) Str(T(EText::Keyboard2), IX + Second, Y + 14, EFont::Bold, 24, Brown, 1, Wide);
			Str(T(EText::Pad), IX + Last, Y + 14, EFont::Bold, 24, Brown, 1, Wide);
			Y += 40;
			const auto Info = [&](EText What, const std::string& Key, const std::string& Other, const std::string& Pad)
			{
				Str(T(What), IX + 26, Y + 30, EFont::Bold, 29, Wine, 0, M.bFriends ? 410.f : 540.f);
				Str(Key, IX + First, Y + 30, EFont::Text, 27, Wine, 1, Wide);
				if (M.bFriends) Str(Other, IX + Second, Y + 30, EFont::Text, 27, Wine, 1, Wide);
				Str(Pad, IX + Last, Y + 30, EFont::Text, 27, Wine, 1, Wide);
				Y += 68;
			};
			Info(EText::CtlRoll, T(EText::KeyRoll), T(EText::KeyRoll2), T(EText::PadRoll));
			Info(EText::CtlTurn, T(EText::KeyTurn), T(EText::KeyTurn2), T(EText::PadStick));
			Info(EText::CtlJump, T(EText::KeySpace), T(EText::KeyEnter), "A");
			Info(EText::CtlLean, T(EText::KeyLean), T(EText::KeyLean2), T(EText::PadLean));
			Info(EText::CtlCamera, "C", "", "Y");
			Info(EText::CtlRetry, "F", T(EText::KeyBackspace), "X");
			Info(EText::CtlRestart, "R", "", T(EText::PadView));
			Info(EText::CtlPause, T(EText::KeyEsc), T(EText::KeyEsc), T(EText::PadMenu));
		}
		else
		{
			// el nombre del idioma va escrito en ese idioma, y la ayuda dice «idioma» en otro: así lo encuentra quien no entiende el actual
			if (M.Languages > 1) Row(IX, Y, IW, T(EText::Language), T(EText::LanguageHint), M.Language, -1, [this](int Dir) { H->ChangeLanguage(Dir); });
			// cambiar Relajado o Real reinicia la partida: solo se ofrece fuera de ella
			if (M.Mode != EMode::Pause) Row(IX, Y, IW, T(EText::Mode), T(EText::ModeHint), T(M.bEasy ? EText::Easy : EText::Real), -1, [this](int) { H->SetEasy(!M.bEasy); });
			Row(IX, Y, IW, T(EText::Meter), T(EText::MeterHint), T(static_cast<EText>(static_cast<int>(EText::MeterAuto) + M.Meter)), -1, [this](int Dir) { H->SetMeter((M.Meter + Dir + 3) % 3); });
			Row(IX, Y, IW, T(EText::Shake), "", T(M.bShake ? EText::Yes : EText::No), -1, [this](int) { H->SetShake(!M.bShake); });
			Row(IX, Y, IW, T(EText::Hints), "", T(M.bHints ? EText::Yes : EText::No), -1, [this](int) { H->SetHints(!M.bHints); });
		}
		// después de las filas: el primer elemento de la lista es el que recibe el foco
		const int Shown = Tab;
		float TabX = X + 1300 - 52;
		float TabSize = 27, Sum = 0;
		for (int Index = 0; Index < 4; ++Index) Sum += H->Measure(EFont::Title, 27, T(static_cast<EText>(static_cast<int>(EText::TabGame) + Index))).X;
		if (Sum > 610) TabSize = std::floor(27 * 610 / Sum); // las cuatro caben junto al título
		for (int Index = 3; Index >= 0; --Index)
		{
			const std::string Name = T(static_cast<EText>(static_cast<int>(EText::TabGame) + Index));
			const float Wide = H->Measure(EFont::Title, TabSize, Name).X + 52;
			TabX -= Wide;
			if (Index == Shown) Box(TabX, 126, Wide, 56, 16, Wax);
			Str(Name, TabX + Wide / 2, 154, EFont::Title, TabSize, Index == Shown ? Cream : Wine, 1);
			Add(TabX, 126, Wide, 56, -1, [this, Index]() { Tab = Index; }, nullptr, false, Name);
			TabX -= 10;
		}
		std::vector<Hint> Hints = {{T(EText::KeyTab), "RB", T(EText::OtherTab), [this]() { Tab = (Tab + 1) % 4; }}};
		if (Tab != 3) Hints.push_back({"LR", "DPAD", T(EText::Change), nullptr});
		Hints.push_back({T(EText::KeyEsc), "B", T(EText::Back), [this]() { GoBack(); }});
		Footer(Hints);
	}

	// ---------- partida ----------
	void UI::DrawHud(double Dt)
	{
		Digits(Time(M.Time), 56, 74, 68, White, 5);
		if (M.BitsTotal > 0)
		{
			Image("Quesito", 58, 122, 46, 40);
			Str(std::to_string(M.Bits) + "/" + std::to_string(M.BitsTotal), 116, 142, EFont::Bold, 34, White, 0, 0, 4);
		}
		const float X = W / 2 - 330, Y = 74, At = 660 * Clamp01(M.Progress);
		Box(X - 11, Y - 11, 682, 22, 11, Wine);
		Box(X - 5, Y - 5, 670, 10, 5, 0x907166);
		Box(X - 5, Y - 5, At + 10, 10, 5, Cheese);
		for (const double Check : M.Checks)
		{
			const float CX = X + 660 * Clamp01(Check);
			Box(CX - 13, Y - 13, 26, 26, 13, Wine);
			Box(CX - 8, Y - 8, 16, 16, 8, Check <= M.Progress + 1e-6 ? Cheese : Cream);
		}
		Image("Bandera", X + 650, Y - 38, 40, 58);
		Image("Queso", X + At - 24, Y - 24, 48, 48);
		DrawMeter(Dt);
		Ring(M.Ring.X * W, M.Ring.Y * Hh, M.Charge);
		if (M.bHints && M.Progress < 1) DrawTip(); // en la meta ya no hay nada que enseñar
	}

	void UI::Ring(float CX, float CY, double Charge)
	{
		if (Charge < 0) return;
		const float Full = 360 * Clamp01(Charge);
		Arc(CX, CY, 52, 0, 360, 30, Wine, 0.85f, false);
		Arc(CX, CY, 52, 216, 270, 16, White, 0.75f, false); // del 85 al 100 %
		if (Full > 1) Arc(CX, CY, 52, -90, Full - 90, 16, Charge >= 0.85 ? White : Cheese, 1, false);
	}

	void UI::DrawMeter(double Dt)
	{
		const float CX = std::min(W - 370, std::max(370.f, M.Mouse.X * W)), CY = std::min(Hh - 250, std::max(300.f, M.Mouse.Y * Hh));
		Meter(MeterShow, M.bMeter, M.Lean, CX, CY, 1, M.bPad ? "LB" : "Q", M.bPad ? "RB" : "E", M.bPad, Dt);
	}

	// Dos arcos a los lados del ratón; se llena el del lado hacia el que cae y se enciende la tecla que endereza
	void UI::Meter(double& Shown, bool bSees, double Lean, float CX, float CY, float Scale, const std::string& Left, const std::string& Right, bool bRound, double Dt)
	{
		const double Far = std::min(1.0, std::fabs(Lean));
		const bool bWant = bSees && M.Meter != 2 && (M.Meter == 1 || !M.bEasy || Far > 0.25);
		Shown = std::min(1.0, std::max(0.0, Shown + (bWant ? Dt : -Dt) / 0.15));
		if (Shown <= 0 || !bSees) return;
		const float Show = static_cast<float>(Shown) * (Far > 0.25 ? 1.f : 0.35f), R = 250 * Scale, Key = std::max(0.72f, Scale);
		const uint32_t Color = Far > 0.7 ? Danger : Far > 0.4 ? Cheese : Cream;
		for (const int Dir : {-1, 1})
		{
			const float From = Dir > 0 ? 38.f : 142.f, To = Dir > 0 ? -38.f : 218.f; // de abajo hacia arriba
			Arc(CX, CY, R, From, To, 30 * Key, Wine, 0.8f * Show, false);
			Arc(CX, CY, R, From, To, 16 * Key, Cream, 0.3f * Show, false);
			if (Lean * Dir > 0.01) Arc(CX, CY, R, From, From + (To - From) * static_cast<float>(Far), 18 * Key, Color, Show, false);
			const bool bLit = Lean * Dir < -0.4; // la tecla que endereza es la del lado contrario
			const float KX = CX + static_cast<float>(Dir) * (R + 68 * Key), Corner = (bRound ? 32.f : 15.f) * Key, Half = 32 * Key;
			Box(KX - Half - 3, CY - Half - 3, 2 * Half + 6, 2 * Half + 6, Corner + 3, bLit ? White : Cream, bLit ? 1 : 0.4f * Show);
			Box(KX - Half, CY - Half, 2 * Half, 2 * Half, Corner, bLit ? Cheese : Wine, bLit ? 1 : 0.9f * Show);
			Str(Dir < 0 ? Left : Right, KX, CY, EFont::Bold, (bRound ? 26.f : 34.f) * Key, bLit ? Wine : Cream, 1, 0, 0, bLit ? 1 : Show);
		}
	}

	void UI::DrawTip()
	{
		const auto Show = [this](const std::string& Key, const std::string& Pad, const std::string& Text)
		{
			const std::string& S = M.bPad ? Pad : Key;
			const float Wide = std::max(40.f, H->Measure(EFont::Bold, 21, S).X + 22) + 10 + H->Measure(EFont::Bold, 29, Text).X + 60, X = W / 2 - Wide / 2, Y = Hh - 78;
			Box(X, Y - 34, Wide, 68, 20, Wine, 0.9f);
			const float Cap = KeyCap(Key, Pad, X + 30, Y - 2);
			Str(Text, X + 40 + Cap, Y, EFont::Bold, 29, Cream);
		};
		const double Far = std::fabs(M.Lean);
		if (M.bMeter && Far > (bLeaning ? 0.3 : 0.55) && LeanTips < 6)
		{
			bLeaning = true;
			Show(M.Lean > 0 ? "Q" : "E", M.Lean > 0 ? "LB" : "RB", T(M.Lean > 0 ? EText::TipRight : EText::TipLeft));
			return;
		}
		if (bLeaning)
		{
			bLeaning = false;
			++LeanTips;
		}
		if (M.bLessons)
		{
			struct Lesson { const char* Id; std::string Key, Pad; EText Text; };
			const Lesson All[] = {
				{"rodar", "W", "RT", EText::TipRoll},
				{"girar", "A D", "L", EText::TipTurn},
				{"equilibrio", "Q E", "LB RB", EText::LessonLean},
				{"frenar", "S", "LT", EText::LessonBrake},
				{"saltar", T(EText::KeySpace), "A", EText::LessonJump},
				{"cargar", T(EText::KeySpace), "A", EText::LessonCharge},
				{"todo", T(EText::KeySpace), "A", EText::LessonAll},
			};
			for (const Lesson& Each : All)
			{
				if (M.Lesson == Each.Id) Show(Each.Key, Each.Pad, T(Each.Text));
			}
			return;
		}
		for (const Level& L : M.Levels)
		{
			if (L.Best >= 0) return; // ya terminó algún lugar: sabe moverse
		}
		if (Learned == 0) Show("W", "RT", T(EText::TipRoll));
		else if (Learned == 1) Show("A D", "L", T(EText::TipTurn));
		else if (Learned == 2) Show(T(EText::KeySpace), "A", T(EText::TipJump));
	}

	// ---------- pausa y meta ----------
	void UI::DrawPause()
	{
		Box(0, 0, W, Hh, 0, Wine, 0.55f);
		Image("Velo", 0, 0, W * 0.56f, Hh);
		Str(T(EText::Pause), Side, 162, EFont::Title, 96, Cheese);
		const bool bDuel = Together();
		if (bDuel) Str(M.Race.bActive ? T(EText::RaceIn, {M.Race.Where}) : T(EText::Friends), 116, 244, EFont::Text, 29, Cream);
		else if (!M.Levels.empty())
		{
			const std::string Falls = M.Falls == 0 ? T(EText::Falls0) : M.Falls == 1 ? T(EText::Falls1) : T(EText::FallsN, {std::to_string(M.Falls)});
			Str(T(EText::PauseInfo, {M.Levels[static_cast<size_t>(M.LevelIndex)].Name, Time(M.Time), Falls}), 116, 244, EFont::Text, 29, Cream);
		}
		float Y = 310;
		MenuItem(Y, T(EText::Resume), "", true, [this]() { H->Resume(); });
		if (!bDuel) MenuItem(Y, T(EText::LastCheck), "", false, [this]() { H->LastCheck(); });
		MenuItem(Y, T(EText::StartOver), "", false, [this, bDuel]() { if (bDuel) H->Rematch(); else H->StartOver(); });
		MenuItem(Y, T(EText::Settings), "", false, [this]() { Open(EScreen::Settings); });
		if (!bDuel) MenuItem(Y, T(EText::OtherPlace), "", false, [this]() { Return = EScreen::Places; H->ToMenu(); });
		MenuItem(Y, T(EText::MainMenu), "", false, [this]() { H->ToMenu(); });
		Footer({{"UD", "DPAD", T(EText::Move), nullptr}, {T(EText::KeyEnter), "A", T(EText::Choose), nullptr}, {T(EText::KeyEsc), "B", T(EText::Resume), [this]() { H->Resume(); }}});
	}

	void UI::DrawEnd()
	{
		if (M.Levels.empty()) return;
		const Level& L = M.Levels[static_cast<size_t>(M.LevelIndex)];
		const bool bMedals = L.Gold > 0;
		Box(0, 0, W, Hh, 0, Wine, 0.4f);
		const float X = W / 2 - 320, Y = 170, TX = X + 230, TW = 850;
		Paper(X, Y, 1130, bMedals ? 704.f : 520.f);
		Str(T(EText::Arrived), TX, Y + 74, EFont::Title, 54, Wax, 0, TW);
		const float Wide = Digits(Time(M.Time), TX, Y + 180, 124, Wine);
		if (M.bRecord)
		{
			Str(T(EText::NewRecord), TX + Wide + 30, Y + (M.PreviousBest >= 0 ? 162.f : 184.f), EFont::Bold, 32, SeaText, 0, TW - Wide - 30);
			if (M.PreviousBest >= 0) Str(T(EText::LessTime, {Seconds(M.PreviousBest - M.Time, M.Decimal)}), TX + Wide + 30, Y + 204, EFont::Bold, 32, SeaText, 0, TW - Wide - 30);
		}
		else if (M.PreviousBest >= 0) Str(T(EText::YourBestIs, {Time(M.PreviousBest)}), TX + Wide + 30, Y + 184, EFont::Bold, 30, Brown, 0, TW - Wide - 30);
		float At = Y + 272;
		const int Won = Medal(L, M.Time);
		if (bMedals)
		{
			// escala: se ve cuánto faltó para la siguiente medalla
			const double Slow = L.Bronze + (L.Bronze - L.Gold) * 0.2, Fast = L.Gold - (L.Bronze - L.Gold) * 0.2;
			const auto Where = [&](double Value) { return TX + 34 + 760 * Clamp01((Slow - Value) / (Slow - Fast)); };
			Box(TX + 34, At + 28, 760, 14, 7, 0xe6cf9d);
			Box(TX + 34, At + 28, std::max(14.f, Where(M.Time) - TX - 34), 14, 7, Sea);
			const double Marks[3] = {L.Bronze, L.Silver, L.Gold};
			for (int Index = 0; Index < 3; ++Index)
			{
				Image(MedalArt[Index + 1], Where(Marks[Index]) - 35, At, 70, 70, M.Time <= Marks[Index] ? 1 : 0.45f);
				Str(Time(Marks[Index]), Where(Marks[Index]), At + 90, EFont::Bold, 23, Wine, 1);
			}
			const double Next = Won == 0 ? L.Bronze : Won == 1 ? L.Silver : L.Gold;
			Str(Won == 3 ? T(EText::AllMedals) : T(EText::MissingFor, {Seconds(M.Time - Next, M.Decimal), T(Won == 0 ? EText::TheBronze : Won == 1 ? EText::TheSilver : EText::TheGold)}), TX, At + 152, EFont::Text, 28, Wine, 0, TW);
			At += 184;
		}
		float FX = TX;
		if (M.BitsTotal > 0)
		{
			Image("Quesito", FX, At + 12, 46, 40);
			FX += 58 + Str(T(EText::BitsOf, {std::to_string(M.Bits), std::to_string(M.BitsTotal)}), FX + 58, At + 32, EFont::Bold, 32, Wine) + 54;
		}
		Str(M.Falls == 0 ? T(EText::Falls0) : M.Falls == 1 ? T(EText::Falls1) : T(EText::FallsN, {std::to_string(M.Falls)}), FX, At + 32, EFont::Bold, 32, Wine);
		At += 88;
		const int Next = M.LevelIndex + 1;
		if (Next < static_cast<int>(M.Levels.size()))
		{
			Button(TX, At, 390, 84, T(EText::NextPlace), true, 0, [this, Next]() { H->PlayLevel(M.Levels[static_cast<size_t>(Next)].GameIndex); });
			Button(TX + 404, At, 216, 84, T(EText::Again), false, 0, [this]() { H->StartOver(); });
			Button(TX + 634, At, 216, 84, T(EText::Places), false, 0, [this]() { Return = EScreen::Places; H->ToMenu(); });
		}
		else
		{
			Button(TX, At, 390, 84, T(EText::Again), true, 0, [this]() { H->StartOver(); });
			Button(TX + 404, At, 446, 84, T(EText::Places), false, 0, [this]() { Return = EScreen::Places; H->ToMenu(); });
		}
		Angle = -7;
		PivotX = X - 170;
		PivotY = Y + (bMedals ? 352.f : 260.f);
		Image(M.Folder + "EtiquetaG_" + Art(L.Id), PivotX - 310, PivotY - 310, 620, 620);
		Angle = 0;
		if (Won) Image(MedalArt[Won], X + 24, PivotY - 98, 196, 196);
	}

	// ---------- duelo ----------
	void UI::DrawDuel()
	{
		const DuelView& D = M.Duel;
		const int Count = static_cast<int>(D.Players.size());
		if (Count == 0) return;
		const float Wide = 400, Gap = 22, First = W / 2 - (Wide * static_cast<float>(Count) + Gap * static_cast<float>(Count - 1)) / 2;
		std::vector<int> Match;
		for (int Index = 0; Index < Count; ++Index)
		{
			const DuelPlayer& P = D.Players[static_cast<size_t>(Index)];
			const float X = First + (Wide + Gap) * static_cast<float>(Index);
			const uint32_t Color = PlayerColor[Index % 4];
			Box(X, 34, Wide, 86, 22, Color);
			Box(X, 34, Wide, 78, 22, 0x3f141a);
			Box(X + 20, 50, 46, 46, 23, Color);
			Str(std::to_string(Index + 1), X + 43, 73, EFont::Bold, 28, 0x1c0a08, 1);
			Str(P.Name, X + 82, 73, EFont::Bold, 26, White, 0, 110);
			const float Step = std::min(37.f, 185.f / static_cast<float>(std::max(1, D.Target)));
			for (int Point = 0; Point < D.Target; ++Point) Image(Point < P.Points ? "Quesito" : "QuesitoVacio", X + 200 + Step * static_cast<float>(Point), 59, 32, 28);
			if (P.Points < D.Target && P.Points + (P.bDouble ? 2 : 1) >= D.Target) Match.push_back(Index);
			if (P.bDouble && !D.bDone)
			{
				Box(X + Wide / 2 - 42, 126, 84, 40, 20, Cheese);
				Str("x2", X + Wide / 2, 146, EFont::Bold, 28, 0x1c0a08, 1);
			}
			if (P.bPin)
			{
				const float PinX = P.Pin.X * W, PinY = P.Pin.Y * Hh;
				Line({{PinX, PinY - 50}, {PinX, PinY - 8}}, 8, Color);
				Box(PinX - 26, PinY - 92, 52, 52, 26, Color);
				Str(std::to_string(Index + 1), PinX, PinY - 66, EFont::Bold, 34, 0x1c0a08, 1);
			}
		}
		if (D.bDone) return;
		const std::string Banner = !Match.empty() ? (Match.size() == 1 ? T(EText::MatchPoint, {D.Players[static_cast<size_t>(Match[0])].Name}) : T(EText::MatchPointMany)) : "";
		Str(Banner, W / 2, 188, EFont::Title, 46, White, 1, W - 2 * Side, 5);
	}

	void UI::Tag(int Player, float CX, float CY, float Size)
	{
		Box(CX - Size / 2, CY - Size / 2, Size, Size, Size / 2, PlayerColor[Player % 4]);
		Str(std::to_string(Player + 1), CX, CY, EFont::Bold, std::round(Size * 0.62f), 0x1c0a08, 1);
	}

	// Tabla del final entre amigos; la primera fila es la de quien gana
	void UI::DrawScores(const std::string& Title, const std::vector<Score>& Rows)
	{
		Box(0, 0, W, Hh, 0, Wine, 0.45f);
		const float X = W / 2 - 500, Y = 190, Tall = 330 + 70 * static_cast<float>(Rows.size());
		Paper(X, Y, 1000, Tall);
		Str(Title, W / 2, Y + 92, EFont::Title, 72, Wax, 1, 900);
		float RowY = Y + 196;
		for (const Score& Each : Rows)
		{
			const float Shift = Each.Place.empty() ? 0.f : 92.f;
			if (&Each == &Rows.front()) Box(X + 90, RowY - 32, 820, 64, 18, Sand);
			Str(Each.Place, X + 112, RowY, EFont::Title, 32, Wax2, 0, 84);
			Tag(Each.Player, X + 135 + Shift, RowY, 46);
			Str(Each.Name, X + 184 + Shift, RowY, EFont::Bold, 34, Wine, 0, 420 - Shift);
			Str(Each.Value, X + 884, RowY, EFont::Bold, 32, Wine, 2, 270);
			RowY += 70;
		}
		const float BY = Y + Tall - 136;
		Button(X + 60, BY, 340, 84, T(EText::Rematch), true, 0, [this]() { H->Rematch(); });
		Button(X + 414, BY, 306, 84, T(EText::ChangeMice), false, 0, [this]() { Return = EScreen::Friends; H->ToMenu(); });
		Button(X + 734, BY, 206, 84, T(EText::MainMenu), false, 0, [this]() { H->ToMenu(); });
	}

	void UI::DrawDuelEnd()
	{
		const DuelView& D = M.Duel;
		const int Count = static_cast<int>(D.Players.size()), Best = D.Winner >= 0 && D.Winner < Count ? D.Winner : 0;
		std::vector<Score> Rows;
		for (int Index = 0; Index < Count; ++Index)
		{
			const DuelPlayer& P = D.Players[static_cast<size_t>(Index)];
			Rows.push_back({Index, "", P.Name, P.Points == 1 ? T(EText::Point1) : T(EText::Points, {std::to_string(P.Points)})});
		}
		std::stable_sort(Rows.begin(), Rows.end(), [&](const Score& A, const Score& B) { return A.Player == Best ? B.Player != Best : B.Player != Best && D.Players[static_cast<size_t>(A.Player)].Points > D.Players[static_cast<size_t>(B.Player)].Points; });
		DrawScores(Count > 0 ? T(EText::Wins, {D.Players[static_cast<size_t>(Best)].Name}) : "", Rows);
	}

	// ---------- carrera ----------
	Area SplitArea(int Count, int Index)
	{
		if (Count < 2) return {};
		if (Count == 2) return {Index == 0 ? 0.f : 0.5f, 0, 0.5f, 1};
		return {Index % 2 == 0 ? 0.f : 0.5f, Index < 2 ? 0.f : 0.5f, 0.5f, 0.5f};
	}

	std::string UI::PlaceName(int Rank) const
	{
		const EText Names4[4] = {EText::Place1, EText::Place2, EText::Place3, EText::Place4};
		return T(Names4[std::min(3, std::max(0, Rank))]);
	}

	void UI::DrawRace(double Dt)
	{
		const int All = std::min(4, static_cast<int>(M.Race.Players.size())), Count = M.Race.Views > 0 ? std::min(All, M.Race.Views) : All;
		for (int Index = 0; Index < Count; ++Index)
		{
			const Area V = SplitArea(Count, Index);
			DrawRaceView(Index, V.X * W, V.Y * Hh, V.W * W, V.H * Hh, Dt);
		}
		if (Count == 3) DrawRaceMap(W / 2, Hh / 2, W / 2, Hh / 2);
		if (Count > 1) Box(W / 2 - 5, 0, 10, Hh, 0, Wine);
		if (Count > 2) Box(0, Hh / 2 - 5, W, 10, 0, Wine);
	}

	void UI::DrawRaceView(int Player, float X, float Y, float InW, float InH, double Dt)
	{
		const RaceView& R = M.Race;
		const RacePlayer& P = R.Players[static_cast<size_t>(Player)];
		const float CX = X + InW / 2, Scale = InH / 1080;
		const bool bHome = P.Finish >= 0, bRun = R.T >= 0 && !bHome && !R.bDone;
		if (P.Fade > 0) Box(X, Y, InW, InH, 0, Wine, Clamp01(P.Fade));

		if (bHome) Box(X, Y, InW, InH, 0, Wine, 0.35f);
		const bool bLastCall = R.Left > R.LastCall - 4 && !R.bDone;
		const float Free = Y + (bLastCall || P.Lifted > 0 ? 270.f : P.MessageOpacity > 0 ? 220.f : 150.f); // bajo el marcador y los avisos

		// los números de los rivales
		for (const RacePin& Pin : P.Pins)
		{
			const float PinX = X + Pin.At.X * InW, PinY = Y + Pin.At.Y * InH;
			if (!bRun || Pin.Player == Player || PinX < X + 30 || PinX > X + InW - 30 || PinY < Free || PinY > Y + InH) continue;
			Line({{PinX, PinY - 32}, {PinX, PinY - 6}}, 6, PlayerColor[Pin.Player % 4]);
			Tag(Pin.Player, PinX, PinY - 46, 38);
		}
		const bool bPad = P.Device >= 0;
		const float Reach = 250 * Scale + 110; // lo que ocupan los arcos y sus teclas a cada lado
		const float MX = std::min(X + InW - Reach, std::max(X + Reach, X + P.Mouse.X * InW)), MY = std::min(Y + InH - 190 * Scale, std::max(Y + 100 + 190 * Scale, Y + P.Mouse.Y * InH));
		Meter(RaceMeter[Player % 4], P.bMeter && bRun, P.Lean, MX, MY, Scale, bPad ? "LB" : P.Device == KeysB ? "N" : "Q", bPad ? "RB" : P.Device == KeysB ? "M" : "E", bPad, Dt);
		if (bRun) Ring(X + P.Ring.X * InW, Y + P.Ring.Y * InH, P.Charge);

		// marcador: quién es, puesto, avance de todos y reloj
		const float MidY = Y + 54, BarW = std::min(InW, 1140.f), BarX = CX - BarW / 2; // con una sola vista no cruza toda la pantalla
		Box(BarX + 20, Y + 20, BarW - 40, 68, 34, Wine, 0.86f);
		Tag(Player, BarX + 54, MidY, 48);
		if (R.T >= 0) Str(PlaceName(P.Place), BarX + 92, MidY, EFont::Title, 42, P.Place == 0 ? Cheese : White, 0, 108);
		const float From = BarX + 222, Long = BarW - 222 - 224;
		Box(From - 5, MidY - 5, Long + 10, 10, 5, 0x907166);
		Box(From - 5, MidY - 5, Long * Clamp01(P.At) + 10, 10, 5, PlayerColor[Player % 4]);
		Image("Bandera", From + Long - 6, MidY - 34, 32, 46);
		for (int Other = 0; Other < static_cast<int>(R.Players.size()); ++Other)
		{
			if (Other == Player) continue;
			const float At = From + Long * Clamp01(R.Players[static_cast<size_t>(Other)].At);
			Box(At - 13, MidY - 13, 26, 26, 13, Wine);
			Box(At - 9, MidY - 9, 18, 18, 9, PlayerColor[Other % 4]);
		}
		Box(From + Long * Clamp01(P.At) - 20, MidY - 20, 40, 40, 20, White);
		Tag(Player, From + Long * Clamp01(P.At), MidY, 32);
		const float ClockX = BarX + BarW - 172;
		if (R.Left >= 0 && !bHome) // lo que queda para llegar
		{
			Box(ClockX - 16, Y + 26, 162, 56, 28, Danger);
			const int Rest = static_cast<int>(std::ceil(R.Left));
			Digits(std::to_string(Rest / 60) + ":" + (Rest % 60 < 10 ? "0" : "") + std::to_string(Rest % 60), ClockX + 22, MidY, 42, White);
		}
		else Digits(Time(bHome ? P.Finish : std::max(0.0, R.T)), ClockX - 12, MidY, 34, White);

		if (R.T < 0 || (P.bRetry && bRun)) RaceKeys(P, CX, Y + InH - 58, InW - 60, R.T < 0);

		// avisos: uno a la vez, el más importante
		const float Big = InH > 700 ? 1.f : 0.72f, SayY = Y + 150;
		if (R.T < 0)
		{
			Str(P.Name, CX, Y + InH * 0.27f, EFont::Title, 56 * Big, PlayerColor[Player % 4], 1, InW - 120, 5);
			Str(std::to_string(static_cast<int>(std::ceil(-R.T))), CX, Y + InH * 0.27f + 150 * Big, EFont::Title, 190 * Big, White, 1, 0, 8);
		}
		else if (bHome)
		{
			const float HomeY = Y + InH * 0.4f;
			Str(PlaceName(P.Place), CX, HomeY, EFont::Title, 190 * Big, P.Place == 0 ? Cheese : White, 1, InW - 120, 8);
			Str(T(EText::Arrived), CX, HomeY + 140 * Big, EFont::Title, 50 * Big, White, 1, InW - 120, 5);
			if (!R.bDone) Str(T(EText::WaitOthers), CX, HomeY + 205 * Big, EFont::Bold, 30, Cream, 1, InW - 120, 4);
		}
		else if (R.T < 0.9) Str(T(EText::Go), CX, Y + InH * 0.27f + 150 * Big, EFont::Title, 150 * Big, Cheese, 1, InW - 80, 8, Clamp01((0.9 - R.T) / 0.3));
		else if (P.Lifted > 0)
		{
			const float A = Clamp01(P.Lifted / 0.3);
			Str(T(EText::LiftTitle), CX, SayY, EFont::Title, 44, Cheese, 1, InW - 80, 5, A);
			Str(T(EText::LiftText), CX, SayY + 48, EFont::Bold, 28, White, 1, InW - 80, 4, A);
		}
		else if (bLastCall)
		{
			std::string First;
			for (const RacePlayer& Each : R.Players) if (Each.Finish >= 0 && Each.Place == 0) First = Each.Name;
			Str(T(EText::FirstHome, {First}), CX, SayY, EFont::Title, 44, White, 1, InW - 80, 5);
			Str(T(EText::TimeLeft, {std::to_string(static_cast<int>(R.LastCall))}), CX, SayY + 48, EFont::Bold, 30, Cheese, 1, InW - 80, 4);
		}
		else if (P.MessageOpacity > 0) Str(P.Message, CX, SayY, EFont::Title, 42, White, 1, InW - 80, 5, Clamp01(P.MessageOpacity));
	}

	// Las teclas de este jugador, al pie de su vista: todas en la cuenta atrás, solo la de volver cuando la necesita
	void UI::RaceKeys(const RacePlayer& P, float CX, float CenterY, float MaxW, bool bLean)
	{
		if (P.Device == Machine) return;
		const bool bWas = M.bPad, bB = P.Device == KeysB;
		M.bPad = P.Device >= 0; // cada vista con los dibujos de su control
		const std::string Lean[2] = {bB ? "N" : "Q", bB ? "M" : "E"}, Back = bB ? T(EText::KeyBackspace) : "F";
		const std::string Says[2] = {T(EText::CtlLean), T(EText::CtlRetry)};
		const auto Cap = [this](const std::string& S) { return std::max(40.f, H->Measure(EFont::Bold, 21, S).X + (M.bPad && S.size() < 3 ? 14.f : 22.f)); };
		const float Keys = bLean ? Cap(M.bPad ? "LB" : Lean[0]) + 6 + Cap(M.bPad ? "RB" : Lean[1]) + 10 + 34 : 0, BackW = Cap(M.bPad ? "X" : Back) + 10;
		float Size = 25;
		const auto Words = [&]() { return (bLean ? H->Measure(EFont::Bold, Size, Says[0]).X : 0.f) + H->Measure(EFont::Bold, Size, Says[1]).X; };
		while (Size > 14 && Keys + BackW + Words() + 40 > MaxW) --Size;
		const float Wide = Keys + BackW + Words();
		float X = CX - Wide / 2;
		Box(X - 20, CenterY - 32, Wide + 40, 64, 32, Wine, 0.86f);
		if (bLean)
		{
			X += KeyCap(Lean[0], "LB", X, CenterY) + 6;
			X += KeyCap(Lean[1], "RB", X, CenterY) + 10;
			X += Str(Says[0], X, CenterY, EFont::Bold, Size, Cream) + 34;
		}
		X += KeyCap(Back, "X", X, CenterY) + 10;
		Str(Says[1], X, CenterY, EFont::Bold, Size, Cream);
		M.bPad = bWas;
	}

	// Con tres jugadores sobra un cuadro: el recorrido visto desde arriba, de la salida (izquierda) a la meta (derecha), y los puestos
	void UI::DrawRaceMap(float X, float Y, float InW, float InH)
	{
		const RaceView& R = M.Race;
		Box(X, Y, InW, InH, 0, 0x2a0a10);
		Str(R.Where, X + 48, Y + 56, EFont::Title, 38, Cheese, 0, InW - 96);
		const int Count = static_cast<int>(R.Players.size());
		if (R.Route.size() > 1)
		{
			const Vec3 A = R.Route.front(), B = R.Route.back();
			const double Long = std::max(1e-6, std::hypot(B.X - A.X, B.Z - A.Z)), DX = (B.X - A.X) / Long, DZ = (B.Z - A.Z) / Long;
			const auto Flat = [&](const Vec3& P) { return Vec2{static_cast<float>((P.X - A.X) * DX + (P.Z - A.Z) * DZ), static_cast<float>((P.Z - A.Z) * DX - (P.X - A.X) * DZ)}; };
			Vec2 Low = Flat(A), High = Low;
			for (const Vec3& P : R.Route)
			{
				const Vec2 At = Flat(P);
				Low = {std::min(Low.X, At.X), std::min(Low.Y, At.Y)};
				High = {std::max(High.X, At.X), std::max(High.Y, At.Y)};
			}
			const float BoxW = InW - 180, BoxH = InH - 300, Zoom = std::min(BoxW / std::max(1.f, High.X - Low.X), BoxH / std::max(1.f, High.Y - Low.Y));
			const float MidX = X + InW / 2, MidY = Y + 110 + BoxH / 2;
			const auto Put = [&](const Vec3& P) // quien se cae lejos no se sale del cuadro
			{
				const Vec2 At = Flat(P);
				return Vec2{std::min(X + InW - 40, std::max(X + 40, MidX + (At.X - (Low.X + High.X) / 2) * Zoom)), std::min(MidY + BoxH / 2 + 24, std::max(MidY - BoxH / 2 - 24, MidY + (At.Y - (Low.Y + High.Y) / 2) * Zoom))};
			};
			std::vector<Vec2> Path;
			for (const Vec3& P : R.Route) Path.push_back(Put(P));
			Line(Path, 16, Rail);
			for (size_t Index = 1; Index + 1 < Path.size(); ++Index) Box(Path[Index].X - 6, Path[Index].Y - 6, 12, 12, 6, Brown);
			Image("Bandera", Path.back().X - 6, Path.back().Y - 58, 40, 58);
			for (int Rank = Count - 1; Rank >= 0; --Rank) // el primero, encima
				for (int Index = 0; Index < Count; ++Index)
				{
					if (R.Players[static_cast<size_t>(Index)].Place != Rank) continue;
					const Vec2 At = R.Players[static_cast<size_t>(Index)].Finish >= 0 ? Path.back() : Put(R.Players[static_cast<size_t>(Index)].Spot);
					Box(At.X - 22, At.Y - 22, 44, 44, 22, White);
					Tag(Index, At.X, At.Y, 36);
				}
		}
		const float Wide = (InW - 72) / static_cast<float>(std::max(1, Count));
		for (int Index = 0; Index < Count; ++Index)
		{
			const RacePlayer& P = R.Players[static_cast<size_t>(Index)];
			const float CardX = X + 24 + Wide * static_cast<float>(P.Place) + 12 * static_cast<float>(P.Place), CardY = Y + InH - 118;
			Box(CardX, CardY, Wide - 12, 84, 20, Wine);
			Str(PlaceName(P.Place), CardX + 16, CardY + 42, EFont::Title, 32, P.Place == 0 ? Cheese : White, 0, 74);
			Tag(Index, CardX + 116, CardY + 42, 38);
			Str(P.Name, CardX + 146, CardY + 27, EFont::Bold, 24, White, 0, Wide - 170);
			Str(P.Finish >= 0 ? Time(P.Finish) : std::to_string(static_cast<int>(100 * Clamp01(P.At))) + " %", CardX + 146, CardY + 58, EFont::Text, 24, Cream, 0, Wide - 170);
		}
	}

	void UI::DrawRaceEnd()
	{
		const RaceView& R = M.Race;
		std::vector<Score> Rows(R.Players.size());
		std::string First;
		for (size_t Index = 0; Index < R.Players.size(); ++Index)
		{
			const RacePlayer& P = R.Players[Index];
			Rows[Index] = {static_cast<int>(Index), PlaceName(P.Place), P.Device == Machine ? T(EText::BotName, {P.Name}) : P.Name, P.Finish >= 0 ? Time(P.Finish) : T(EText::NotArrived)};
			if (P.Place == 0) First = P.Name;
		}
		std::stable_sort(Rows.begin(), Rows.end(), [&](const Score& A, const Score& B) { return R.Players[static_cast<size_t>(A.Player)].Place < R.Players[static_cast<size_t>(B.Player)].Place; });
		DrawScores(T(EText::Wins, {First}), Rows);
	}

	int UI::Page() const
	{
		if (M.Mode == EMode::Play) return 100;
		if (M.Mode == EMode::End) return 101;
		if (Now == EScreen::Settings) return 10 + Tab;
		return M.Mode == EMode::Pause ? 102 : static_cast<int>(Now);
	}

	const std::vector<Cmd>& UI::Draw(const Model& InModel, float Width, float Height, double Dt)
	{
		M = InModel;
		W = Width;
		Hh = Height;
		if (!M.Levels.empty()) M.LevelIndex = std::min(static_cast<int>(M.Levels.size()) - 1, std::max(0, M.LevelIndex));
		if (!M.Wheels.empty()) M.WheelIndex = std::min(static_cast<int>(M.Wheels.size()) - 1, std::max(0, M.WheelIndex));
		if (M.Mode == EMode::Play && !Together())
		{
			RollTime = M.bRolling ? RollTime + Dt : RollTime;
			if (Learned == 0 && RollTime > 0.8) Learned = 1;
			else if (Learned == 1 && M.bTurning) Learned = 2;
			if (M.bJumped) Learned = std::max(Learned, 3);
		}
		if (Page() != LastPage)
		{
			LastPage = Page();
			Focused = Now == EScreen::Places && M.Mode == EMode::Menu ? Place : M.Mode == EMode::Menu && Now == EScreen::Garage ? std::max(0, M.MouseIndex) : 0;
			PressPage = -1;
		}
		if (Want >= 0) Focused = Want;
		Want = -1;
		Out.clear();
		Items.clear();
		Names.clear();
		Angle = 0;

		if (M.Mode == EMode::Play)
		{
			if (M.Race.bActive) DrawRace(Dt);
			else if (M.Duel.bActive) DrawDuel();
			else DrawHud(Dt);
			if (M.MessageOpacity > 0 && !M.Race.bActive) Str(M.Message, W / 2, 290, EFont::Title, 58, White, 1, W - 2 * Side, 5, Clamp01(M.MessageOpacity));
		}
		// en el final no se apaga: caer al vacío después de la meta dejaba el fondo liso
		if (M.Fade > 0 && M.Mode != EMode::End) Box(0, 0, W, Hh, 0, Wine, Clamp01(M.Fade));
		if (M.Mode == EMode::End) M.Race.bActive ? DrawRaceEnd() : M.Duel.bActive ? DrawDuelEnd() : DrawEnd();
		else if (M.Mode != EMode::Play && Now == EScreen::Settings) DrawSettings();
		else if (M.Mode == EMode::Pause) DrawPause();
		else if (M.Mode == EMode::Menu)
		{
			switch (Now)
			{
			case EScreen::Places: DrawPlaces(); break;
			case EScreen::Garage: DrawGarage(); break;
			case EScreen::Friends: DrawFriends(); break;
			default: DrawMenu(); break;
			}
		}
		Layers();
		return Out;
	}

	double UI::MenuFraction() const
	{
		if (M.Mode != EMode::Menu) return 0;
		return Now == EScreen::Menu ? 470.0 / W : Now == EScreen::Garage ? std::min(0.5, 860.0 / W) : 0;
	}

	// ---------- moverse ----------
	void UI::Enter(EMode Mode)
	{
		M.Mode = Mode;
		Now = EScreen::Menu;
		if (Mode == EMode::Menu)
		{
			Place = M.LevelIndex;
			if (Return != EScreen::Menu) Open(Return);
			Return = EScreen::Menu;
		}
		if (Mode == EMode::Play) MeterShow = RaceMeter[0] = RaceMeter[1] = RaceMeter[2] = RaceMeter[3] = 0;
		LastPage = -1;
	}

	void UI::Open(EScreen To)
	{
		if (To == EScreen::Friends)
		{
			if (Return == EScreen::Friends && Room.Humans() > 0) Room.Unready();
			else Room.Reset(static_cast<int>(M.Mice.size()), Game > 0 ? M.bRaceBots : M.bBots);
		}
		if (To == EScreen::Settings)
		{
			Tab = 0;
			H->ReadGraphics();
		}
		if (To == EScreen::Places) Place = M.LevelIndex;
		Now = To;
		LastPage = -1;
	}

	void UI::GoBack()
	{
		// en la pausa, «Menu» es la propia pausa
		if (M.Mode == EMode::Pause && Now == EScreen::Menu) H->Resume();
		else if (M.Mode == EMode::End)
		{
			Return = Together() ? EScreen::Menu : EScreen::Places;
			H->ToMenu();
		}
		else
		{
			const EScreen From = Now;
			Now = EScreen::Menu;
			LastPage = -1;
			// vuelve sobre la opción por la que se entró
			const int Friends = M.bFriends ? 1 : 0;
			if (M.Mode == EMode::Pause) Want = Together() ? 2 : 3;
			else Want = From == EScreen::Friends ? 1 : From == EScreen::Garage ? 1 + Friends : From == EScreen::Settings ? 2 + Friends : 0;
		}
	}

	void UI::Fire(int Index)
	{
		if (Index < 0 || Index >= static_cast<int>(Items.size())) return;
		// copia: la acción puede cambiar de pantalla y rehacer la lista
		const std::function<void()> Act = Items[static_cast<size_t>(Index)].Act;
		if (!Act) return;
		H->Sound();
		Act();
	}

	void UI::MoveFocus(int DX, int DY)
	{
		const int Count = static_cast<int>(Items.size());
		if (Focused < 0 || Focused >= Count || !Items[static_cast<size_t>(Focused)].bFocus) return;
		const Item& Is = Items[static_cast<size_t>(Focused)];
		if (DX != 0 && Is.Adjust)
		{
			const std::function<void(int)> Adjust = Is.Adjust;
			H->Sound();
			Adjust(DX);
			return;
		}
		int Best = -1;
		if (DX != 0)
		{
			for (int Index = Focused + DX; Index >= 0 && Index < Count; Index += DX)
			{
				if (Items[static_cast<size_t>(Index)].bFocus && Items[static_cast<size_t>(Index)].Row == Is.Row)
				{
					Best = Index;
					break;
				}
			}
		}
		else
		{
			int Rows = 0;
			for (const Item& Each : Items) Rows = Each.bFocus ? std::max(Rows, Each.Row + 1) : Rows;
			float Near = 1e9f;
			for (int Step = 1; Step < Rows && Best < 0; ++Step)
			{
				const int Want2 = ((Is.Row + DY * Step) % Rows + Rows) % Rows;
				for (int Index = 0; Index < Count; ++Index)
				{
					const Item& Each = Items[static_cast<size_t>(Index)];
					const float Far = std::fabs(Each.X + Each.W / 2 - Is.X - Is.W / 2);
					if (Each.bFocus && Each.Row == Want2 && Far < Near)
					{
						Near = Far;
						Best = Index;
					}
				}
			}
		}
		if (Best >= 0) Focused = Best;
	}

	bool UI::KeyDown(EKey Key, bool bRepeat)
	{
		if (M.Mode == EMode::Play || Key == EKey::None) return false;
		if (InLobby()) return true; // la sala recibe sus teclas por LobbyKey
		const bool bSettings = Now == EScreen::Settings && M.Mode != EMode::End;
		const bool bPlaces = Now == EScreen::Places && M.Mode == EMode::Menu;
		switch (Key)
		{
		case EKey::Up: MoveFocus(0, -1); break;
		case EKey::Down: MoveFocus(0, 1); break;
		case EKey::Left: MoveFocus(-1, 0); break;
		case EKey::Right: MoveFocus(1, 0); break;
		case EKey::Accept:
			if (!bRepeat)
			{
				PressPage = Page();
				PressItem = Focused;
			}
			break;
		case EKey::Back:
			if (!bRepeat) GoBack();
			break;
		case EKey::Start:
			if (!bRepeat && M.Mode == EMode::Pause) H->Resume();
			break;
		case EKey::Tab:
		case EKey::Next:
		case EKey::Prev:
			if (bRepeat) break;
			if (bSettings) Tab = (Tab + (Key == EKey::Prev ? 3 : 1)) % 4;
			else if (bPlaces && Key == EKey::Tab) H->SetEasy(!M.bEasy);
			break;
		case EKey::Alt:
			if (!bRepeat && bPlaces) H->SetEasy(!M.bEasy);
			break;
		default: break;
		}
		return true;
	}

	// Se elige al soltar, como un botón: así la tecla no llega apretada a la partida
	bool UI::KeyUp(EKey Key)
	{
		if (M.Mode == EMode::Play) return false;
		if (Key == EKey::Accept && PressPage == Page() && PressItem == Focused)
		{
			PressPage = -1;
			if (Focused < static_cast<int>(Items.size()) && Focused >= 0 && Items[static_cast<size_t>(Focused)].bFocus) Fire(Focused);
		}
		return true;
	}

	bool UI::LobbyKey(int Device, EKey Key)
	{
		if (!InLobby()) return false;
		// Esc es de todo el teclado: si WASD no está dentro, saca a las flechas
		if (Device == KeysA && Key == EKey::Back && Room.Find(KeysA) < 0 && Room.Find(KeysB) >= 0) Device = KeysB;
		if (Key == EKey::Up || Key == EKey::Down) // qué se juega lo cambia cualquiera
		{
			const int Games = static_cast<int>(Races().size()) + 1;
			if (Games > 1)
			{
				Game = (Game + (Key == EKey::Up ? Games - 1 : 1)) % Games;
				H->Sound();
			}
			return true;
		}
		switch (Room.Press(Device, Key))
		{
		case Lobby::EResult::Changed: H->Sound(); break;
		case Lobby::EResult::Start: StartLobby(); break;
		case Lobby::EResult::Exit: GoBack(); break;
		default: break;
		}
		return true;
	}

	void UI::PointerMove(float X, float Y)
	{
		if (bDragging)
		{
			H->TurnCamera(X - DragX);
			DragX = X;
			return;
		}
		if (X == PX && Y == PY) return;
		PX = X;
		PY = Y;
		if (M.Mode == EMode::Play) return;
		for (int Index = 0; Index < static_cast<int>(Items.size()); ++Index)
		{
			const Item& I = Items[static_cast<size_t>(Index)];
			if (I.bFocus && X >= I.X && X < I.X + I.W && Y >= I.Y && Y < I.Y + I.H) Focused = Index;
		}
	}

	bool UI::PointerDown(float X, float Y)
	{
		if (M.Mode == EMode::Play) return false;
		PressPage = -1;
		// de atrás hacia delante: gana lo último que se dibujó
		for (int Index = static_cast<int>(Items.size()) - 1; Index >= 0; --Index)
		{
			const Item& I = Items[static_cast<size_t>(Index)];
			if (X < I.X || X >= I.X + I.W || Y < I.Y || Y >= I.Y + I.H) continue;
			if (I.bFocus) Focused = Index;
			PressPage = Page();
			PressItem = Index;
			bPointerPress = true;
			return true;
		}
		bDragging = M.Mode == EMode::Menu && (Now == EScreen::Menu || Now == EScreen::Garage);
		DragX = X;
		return false;
	}

	void UI::PointerUp(float X, float Y)
	{
		bDragging = false;
		if (!bPointerPress) return;
		bPointerPress = false;
		if (PressPage != Page() || PressItem < 0 || PressItem >= static_cast<int>(Items.size())) return;
		PressPage = -1;
		const Item& I = Items[static_cast<size_t>(PressItem)];
		if (X < I.X || X >= I.X + I.W || Y < I.Y || Y >= I.Y + I.H) return;
		if (I.Adjust)
		{
			// en una fila con flechas, el mouse baja desde el centro del valor hacia la izquierda y sube hacia la derecha
			const std::function<void(int)> Adjust = I.Adjust;
			const float Middle = I.X + I.W - (I.W > 1000 ? 290.f : 126.f);
			H->Sound();
			Adjust(X < Middle && X > Middle - 260 ? -1 : 1);
		}
		else Fire(PressItem);
	}
}
