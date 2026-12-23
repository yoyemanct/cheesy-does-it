#include "RCUI/SRCRoot.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCGameMode.h"
#include "RCGame/RCSaveGame.h"
#include "RCUI/RCLang.h"
#include "RCUI/RCUIAssets.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"

static std::string RCUtf8(const FText& Text) { return std::string(TCHAR_TO_UTF8(*Text.ToString())); }

// ---------- teclas ----------
static rcui::EKey RCKey(const FKey& Key)
{
	using rcui::EKey;
	if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up) return EKey::Up;
	if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down) return EKey::Down;
	if (Key == EKeys::Left || Key == EKeys::A || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftStick_Left) return EKey::Left;
	if (Key == EKeys::Right || Key == EKeys::D || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_LeftStick_Right) return EKey::Right;
	if (Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) return EKey::Accept;
	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) return EKey::Back;
	if (Key == EKeys::Tab) return EKey::Tab;
	if (Key == EKeys::Gamepad_FaceButton_Top) return EKey::Alt;
	if (Key == EKeys::Gamepad_LeftShoulder) return EKey::Prev;
	if (Key == EKeys::Gamepad_RightShoulder) return EKey::Next;
	if (Key == EKeys::P || Key == EKeys::Gamepad_Special_Right) return EKey::Start;
	return EKey::None;
}

// Ve las teclas antes que el resto de Slate: sabe si se usa mando, y en la sala separa a cada jugador por su dispositivo
class FRCInputWatch : public IInputProcessor
{
public:
	explicit FRCInputWatch(const TWeakPtr<SRCRoot>& InRoot) : Root(InRoot) {}
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
	{
		const TSharedPtr<SRCRoot> Pinned = Root.Pin();
		if (!Pinned.IsValid()) return false;
		Pinned->SawDevice(InKeyEvent.GetKey().IsGamepadKey());
		return Pinned->LobbyKeyDown(InKeyEvent);
	}
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
	{
		if (const TSharedPtr<SRCRoot> Pinned = Root.Pin(); Pinned.IsValid() && InAnalogInputEvent.GetKey().IsGamepadKey() && FMath::Abs(InAnalogInputEvent.GetAnalogValue()) > 0.5f) Pinned->SawDevice(true);
		return false;
	}
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
	{
		if (const TSharedPtr<SRCRoot> Pinned = Root.Pin()) Pinned->SawDevice(false);
		return false;
	}

private:
	TWeakPtr<SRCRoot> Root;
};

bool SRCRoot::LobbyKeyDown(const FKeyEvent& Event)
{
	if (!Core->InLobby()) return false;
	const FKey Key = Event.GetKey();
	const rcui::EKey Is = RCKey(Key);
	if (Is == rcui::EKey::None) return false;
	if (Event.IsRepeat()) return true;
	const bool bArrows = Key == EKeys::Left || Key == EKeys::Right || Key == EKeys::Enter;
	return Core->LobbyKey(Key.IsGamepadKey() ? Event.GetInputDeviceId().GetId() : bArrows ? rcui::KeysB : rcui::KeysA, Is);
}

FReply SRCRoot::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return Core->KeyDown(RCKey(InKeyEvent.GetKey()), InKeyEvent.IsRepeat()) ? FReply::Handled() : FReply::Unhandled();
}

FReply SRCRoot::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return Core->KeyUp(RCKey(InKeyEvent.GetKey())) ? FReply::Handled() : FReply::Unhandled();
}

FReply SRCRoot::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	// la palanca ya llega como teclas (Gamepad_LeftStick_*); aquí solo se evita que Slate mueva su propio foco
	return Playing() ? FReply::Unhandled() : FReply::Handled();
}

// ---------- mouse ----------
float SRCRoot::ScaleFor(const FGeometry& Geometry)
{
	const FVector2D Size(Geometry.GetLocalSize());
	return Size.X < 1 || Size.Y < 1 ? 1.f : static_cast<float>(FMath::Min(Size.X / 1920.0, Size.Y / 1080.0));
}

rcui::Vec2 SRCRoot::ToCanvas(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	const FVector2D Local(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const float Scale = ScaleFor(Geometry);
	return {static_cast<float>(Local.X) / Scale, static_cast<float>(Local.Y) / Scale};
}

FReply SRCRoot::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (Playing()) return FReply::Unhandled();
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const rcui::Vec2 At = ToCanvas(MyGeometry, MouseEvent);
		Core->PointerDown(At.X, At.Y);
	}
	return FReply::Handled().SetUserFocus(AsShared(), EFocusCause::Mouse);
}

FReply SRCRoot::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (Playing()) return FReply::Unhandled();
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const rcui::Vec2 At = ToCanvas(MyGeometry, MouseEvent);
		Core->PointerUp(At.X, At.Y);
	}
	return FReply::Handled();
}

FReply SRCRoot::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (Playing()) return FReply::Unhandled();
	if (!MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton)) Core->PointerUp(-1.f, -1.f); // se soltó fuera de la ventana
	// el puntero solo elige cuando se mueve: quieto sobre la ventana al abrirla marcaba lo que tuviera debajo, incluso Salir
	const bool bMoved = bPointerSeen && !MouseEvent.GetCursorDelta().IsNearlyZero();
	bPointerSeen = true;
	if (!bMoved) return FReply::Handled();
	const rcui::Vec2 At = ToCanvas(MyGeometry, MouseEvent);
	Core->PointerMove(At.X, At.Y);
	return FReply::Handled();
}

// ---------- vida ----------
void SRCRoot::Construct(const FArguments& InArgs)
{
	Game = InArgs._Game;
	Core = MakeUnique<rcui::UI>(static_cast<rcui::Host&>(*this));
	SetCanTick(true);
	ForceVolatile(true);
	SetVisibility(TAttribute<EVisibility>::CreateLambda([this]() { return Playing() ? EVisibility::HitTestInvisible : EVisibility::Visible; }));
	ReadGraphics();
	FillModel();
	Watch = MakeShared<FRCInputWatch>(TWeakPtr<SRCRoot>(SharedThis(this)));
	FSlateApplication::Get().RegisterInputPreProcessor(Watch);
}

SRCRoot::~SRCRoot()
{
	if (Watch.IsValid() && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Watch);
}

bool SRCRoot::Playing() const { return Game.IsValid() && Game->GetMode() == ERCMode::Play; }

bool SRCRoot::InSettings() const { return Core.IsValid() && Core->Screen() == rcui::EScreen::Settings; }
double SRCRoot::MenuFraction() const { return Core.IsValid() ? Core->MenuFraction() : 0.0; }

static rcui::EMode RCMode(ERCMode Mode)
{
	return Mode == ERCMode::Play ? rcui::EMode::Play : Mode == ERCMode::Pause ? rcui::EMode::Pause : Mode == ERCMode::End ? rcui::EMode::End : rcui::EMode::Menu;
}

void SRCRoot::FocusFirst(ERCMode Mode)
{
	FillModel();
	Model.Mode = RCMode(Mode);
	Core->Enter(Model.Mode);
	PendingFrames = 2; // el foco se pide cuando el cambio de modo ya se aplicó
}

FVector2D SRCRoot::ComputeDesiredSize(float LayoutScaleMultiplier) const { return FVector2D::ZeroVector; }

void SRCRoot::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SLeafWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (!Game.IsValid()) return;
	const rcui::EMode Before = Model.Mode;
	FillModel();
	if (Model.Mode != Before) Core->Enter(Model.Mode); // SetMode no avisa al pasar a Play
	const FVector2D Size(AllottedGeometry.GetLocalSize());
	const float Scale = ScaleFor(AllottedGeometry);
	Commands = &Core->Draw(Model, static_cast<float>(Size.X) / Scale, static_cast<float>(Size.Y) / Scale, InDeltaTime);
	if (PendingFrames > 0 && --PendingFrames == 0 && !Playing())
	{
		// los menús, la pausa y el final los puede manejar cualquier mando
		FSlateApplication::Get().SetAllUserFocus(AsShared(), EFocusCause::SetDirectly);
	}
}

// ---------- pintar ----------
int32 SRCRoot::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (!Commands) return LayerId;
	FRCUIAssets& Assets = FRCUIAssets::Get();
	const float Scale = ScaleFor(AllottedGeometry);
	int32 Top = LayerId;
	for (const rcui::Cmd& C : *Commands)
	{
		const int32 Layer = LayerId + C.Layer;
		Top = FMath::Max(Top, Layer);
		FLinearColor Color(FColor(static_cast<uint8>(C.Rgb >> 16 & 255), static_cast<uint8>(C.Rgb >> 8 & 255), static_cast<uint8>(C.Rgb & 255)));
		Color.A = C.A;
		const FVector2f Size(C.W, C.H);
		const FSlateLayoutTransform Place(Scale, FVector2f(C.X * Scale, C.Y * Scale));
		const FPaintGeometry At = C.Angle == 0.f || C.W <= 0.f || C.H <= 0.f
			? AllottedGeometry.ToPaintGeometry(Size, Place)
			: AllottedGeometry.ToPaintGeometry(Size, Place, FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(C.Angle))), FVector2f((C.PivotX - C.X) / C.W, (C.PivotY - C.Y) / C.H));
		switch (C.Kind)
		{
		case rcui::ECmd::Box:
			FSlateDrawElement::MakeBox(OutDrawElements, Layer, At, Assets.Box(C.Radius), ESlateDrawEffect::None, Color);
			break;
		case rcui::ECmd::Image:
			if (const FSlateBrush* Brush = Assets.Image(C.S)) FSlateDrawElement::MakeBox(OutDrawElements, Layer, At, Brush, ESlateDrawEffect::None, Color);
			break;
		case rcui::ECmd::Text:
			FSlateDrawElement::MakeText(OutDrawElements, Layer, At, FString(UTF8_TO_TCHAR(C.S.c_str())), Assets.Font(C.Font, C.Size, C.Outline), ESlateDrawEffect::None, Color);
			break;
		case rcui::ECmd::Line:
		{
			TArray<FVector2f> Points;
			Points.Reserve(static_cast<int32>(C.Points.size()));
			for (const rcui::Vec2& P : C.Points) Points.Add(FVector2f(P.X - C.X, P.Y - C.Y));
			// SIN COMPROBAR: Slate toma el grosor en píxeles de pantalla, así que se multiplica por la escala total
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, At, Points, ESlateDrawEffect::None, Color, true, C.Thick * Scale * AllottedGeometry.Scale);
			break;
		}
		}
	}
	return Top;
}

std::string SRCRoot::Text(rcui::EText Id) const { return FRCUIAssets::Get().Text(Id); }

rcui::Vec2 SRCRoot::Measure(rcui::EFont Font, float Size, const std::string& S) const
{
	const FVector2D Is(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(FString(UTF8_TO_TCHAR(S.c_str())), FRCUIAssets::Get().Font(Font, Size, 0.f)));
	return {static_cast<float>(Is.X), static_cast<float>(Is.Y)};
}

// Tiempos de oro, plata y bronce, en segundos. PROVISIONALES: salen de los jugadores simulados (oro, cerca de 1,1 veces una vuelta limpia; plata, 1,3; bronce, 1,8). Ajustar con personas.
static void RCMedals(rcui::Level& Level)
{
	struct FMedals { const char* Id; double Gold, Silver, Bronze; };
	static const FMedals All[] = {
		{"cueva", 43, 52, 68},
		{"paris", 60, 72, 90},
		{"cielo1", 31, 37, 50},
		{"cielo2", 41, 50, 66},
		{"cielo3", 47, 56, 75},
		{"relojero", 43, 52, 70},
		{"puerto", 46, 55, 74},
		{"japon", 45, 54, 75},
		{"china", 45, 54, 75},
		{"abuela", 58, 70, 97},
	};
	for (const FMedals& One : All)
	{
		if (Level.Id != One.Id) continue;
		Level.Gold = One.Gold;
		Level.Silver = One.Silver;
		Level.Bronze = One.Bronze;
	}
}

void SRCRoot::FillModel()
{
	if (!Game.IsValid() || !Game->GetSave()) return;
	const URCSaveGame& Save = *Game->GetSave();
	FRCUIAssets& Assets = FRCUIAssets::Get();
	Model.Mode = RCMode(Game->GetMode());
	Model.bPad = bPad;

	Model.Levels.clear();
	TArray<int32> Orders;
	for (int32 Index = 0; Index < RCNames::LevelCount; ++Index)
	{
		if (!RCNames::LevelShown(Index) && Index != Save.LevelIndex) continue;
		rcui::Level Level;
		const FString Id = RCNames::LevelId(Index);
		Level.Id = TCHAR_TO_UTF8(*Id);
		Level.GameIndex = Index;
		rcui::EText Title, Words;
		int Order = 0;
		if (RCNames::LevelShown(Index) && rcui::Known(Level.Id, Title, Words, Level.Grade, Order))
		{
			Level.Name = Assets.Text(Title);
			Level.Text = Assets.Text(Words);
		}
		else
		{
			Order = 100 + Index;
			Level.Name = RCUtf8(RCNames::LevelName(Index));
			Level.Text = RCUtf8(RCNames::LevelHint(Index));
		}
		Level.Best = Game->BestTime(Index);
		if (const int32* Bits = Save.BestBits.Find(Id)) Level.Bits = *Bits;
		if (const int32* Bits = Save.LevelBits.Find(Id)) Level.BitsTotal = *Bits;
		if (Index == Save.LevelIndex) Level.BitsTotal = Game->BitsTotal();
		RCMedals(Level);
		Level.bRace = RCNames::LevelShown(Index) && Game->CanRace(Index);
		int32 At = 0;
		while (At < Orders.Num() && Orders[At] <= Order) ++At;
		Orders.Insert(Order, At);
		Model.Levels.insert(Model.Levels.begin() + At, Level);
	}
	Model.LevelIndex = 0;
	for (size_t Index = 0; Index < Model.Levels.size(); ++Index)
	{
		if (Model.Levels[Index].GameIndex == Save.LevelIndex) Model.LevelIndex = static_cast<int>(Index);
	}
	// quien nunca terminó un lugar empieza por la cueva; mientras no pulse «Jugar», detrás del menú sigue el lugar cargado
	Model.bNewcomer = false;
	for (size_t Index = 0; Index < Model.Levels.size() && Model.Mode == rcui::EMode::Menu && Save.BestTimes.Num() == 0; ++Index)
	{
		if (Model.Levels[Index].Id != "cueva") continue;
		Model.LevelIndex = static_cast<int>(Index);
		Model.bNewcomer = true;
	}

	Model.Wheels.clear();
	for (int32 Index = 0; Index < RCNames::WheelCount; ++Index)
	{
		const rc::WheelStats& Stats = rc::GetWheel(static_cast<rc::EWheel>(Index));
		Model.Wheels.push_back({RCUtf8(RCNames::WheelName(Index)), RCUtf8(RCNames::WheelHint(Index)), Stats.V, Stats.Jump, Stats.Stab});
	}
	Model.Mice.clear();
	for (int32 Index = 0; Index < RCNames::MouseCount; ++Index) Model.Mice.push_back(RCUtf8(RCNames::MouseName(Index)));
	Model.WheelIndex = Save.WheelIndex;
	Model.MouseIndex = Save.MouseIndex;
	Model.bEasy = Save.bEasy;
	Model.bShake = Save.bShake;
	Model.bHints = Save.bHints;
	Model.Meter = FMath::Clamp(Save.MeterMode, 0, 2);
	Model.Volume[0] = Save.MasterVolume;
	Model.Volume[1] = Save.MusicVolume;
	Model.Volume[2] = Save.SfxVolume;

	using rcui::EText;
	Model.Graphics[0] = Text(Graphics.Window == 0 ? EText::Fullscreen : Graphics.Window == 1 ? EText::Borderless : EText::Windowed);
	Model.Graphics[1] = Resolutions.IsValidIndex(Graphics.Resolution) ? std::to_string(Resolutions[Graphics.Resolution].X) + " x " + std::to_string(Resolutions[Graphics.Resolution].Y) : "";
	Model.Graphics[2] = Text(Graphics.Quality == 0 ? EText::Low : Graphics.Quality == 1 ? EText::Medium : Graphics.Quality == 2 ? EText::High : EText::Epic);
	Model.Graphics[3] = Text(Graphics.bVSync ? EText::Yes : EText::No);

	Model.Languages = RCLang::Count();
	Model.Language = RCLang::Find("Idioma", "Español");
	Model.Decimal = RCLang::Find("Decimal", ",");
	Model.Folder = RCLang::Code() == TEXT("es") ? std::string() : std::string(TCHAR_TO_UTF8(*RCLang::Code())) + "/";

	Model.bFriends = Game->HasFriends();
	Model.bBots = Game->HasBots();
	Model.bRaceBots = Game->HasRaceBots();
	Model.Duel = rcui::DuelView();
	Game->FillDuel(Model.Duel);
	Model.Race = rcui::RaceView();
	Game->FillRace(Model.Race);
	FillRun();
}

void SRCRoot::FillRun()
{
	Model.Message = RCUtf8(Game->Message());
	Model.MessageOpacity = Game->MessageOpacity();
	Model.Fade = Game->FadeOpacity();
	Model.bMeter = false;
	Model.Charge = -1;
	Model.Checks.clear();
	const rc::Sim* Sim = Game->GetSim();
	if (!Sim || !Sim->W) return;
	Model.Time = Sim->Time;
	Model.Falls = Sim->Falls;
	Model.Bits = Game->BitsTaken();
	Model.BitsTotal = Game->BitsTotal();
	Model.bRecord = Game->IsRecord();
	Model.PreviousBest = Game->PreviousBest();
	Model.Lean = Sim->Phi / Sim->LeanLimit();
	Model.bRolling = FMath::Abs(Sim->V) > 2;
	Model.bTurning = FMath::Abs(Sim->YawR) > 0.4;
	Model.bJumped = Sim->bJumped;
	Model.bLessons = Game->HasLessons();
	Model.Lesson = TCHAR_TO_UTF8(*Game->Lesson());

	if (Sim->W->Finish.bValid)
	{
		std::vector<rcui::Vec3> Route = {{Sim->W->Start.X, Sim->W->Start.Y, Sim->W->Start.Z}};
		for (const rc::Respawn& Check : Sim->W->Checks) Route.push_back({Check.X, Check.Y, Check.Z});
		Route.push_back({Sim->W->Finish.X, Sim->W->Finish.Y, Sim->W->Finish.Z});
		Model.Progress = Sim->bDone ? 1.0 : rcui::Progress(Route, Sim->CheckIndex, {Sim->X, Sim->Y, Sim->Z});
		Model.Checks = rcui::CheckMarks(Route);
	}
	else Model.Progress = 0;

	if (Model.Mode != rcui::EMode::Play) return;
	FVector2D At;
	float Amount = 0.f;
	if (Game->ChargeRing(At, Amount))
	{
		Model.Ring = {static_cast<float>(At.X), static_cast<float>(At.Y)};
		Model.Charge = Amount;
	}
	const APlayerController* PC = Game->GetWorld() ? Game->GetWorld()->GetFirstPlayerController() : nullptr;
	int32 Width = 0, Height = 0;
	if (PC) PC->GetViewportSize(Width, Height);
	if (Width > 0 && Height > 0 && Sim->State == rc::EState::Play && !Sim->bDone && PC->ProjectWorldLocationToScreen(RCConv::Position(Sim->X, Sim->Y + 1.3, Sim->Z), At))
	{
		Model.bMeter = true;
		Model.Mouse = {static_cast<float>(At.X / Width), static_cast<float>(At.Y / Height)};
	}
}

// ---------- órdenes ----------
void SRCRoot::Sound() { if (Game.IsValid()) Game->ButtonSound(); }
void SRCRoot::Resume() { if (Game.IsValid()) Game->Resume(); }
void SRCRoot::StartOver() { if (Game.IsValid()) Game->StartRun(); }
void SRCRoot::ToMenu() { if (Game.IsValid()) Game->ToMenu(); }
void SRCRoot::Quit() { if (Game.IsValid()) Game->Quit(); }
void SRCRoot::SetWheel(int Index) { if (Game.IsValid()) Game->ChooseWheel(Index); }
void SRCRoot::SetMouse(int Index) { if (Game.IsValid()) Game->ChooseMouse(Index); }
void SRCRoot::SetEasy(bool bEasy) { if (Game.IsValid()) Game->ChooseEasy(bEasy); }
void SRCRoot::SetMeter(int Value) { if (Game.IsValid()) Game->ChooseMeter(Value); }
void SRCRoot::SetShake(bool bOn) { if (Game.IsValid()) Game->ChooseShake(bOn); }
void SRCRoot::SetHints(bool bOn) { if (Game.IsValid()) Game->ChooseHints(bOn); }
void SRCRoot::ChangeLanguage(int Dir) { if (Game.IsValid()) Game->ChooseLanguage(RCLang::Step(Dir)); }
void SRCRoot::ChangeVolume(int Which, int Step) { if (Game.IsValid()) Game->ChangeVolume(Which, Step); }
void SRCRoot::StartRace(const std::vector<rcui::Seat>& Line, int GameIndex) { if (Game.IsValid()) Game->StartRace(Line, GameIndex); }
void SRCRoot::StartFriends(const std::vector<rcui::Seat>& Line) { if (Game.IsValid()) Game->StartFriends(Line); }
void SRCRoot::Rematch() { if (Game.IsValid()) Game->Rematch(); }
void SRCRoot::TurnCamera(double Pixels) { if (Game.IsValid()) Game->TurnMenuCamera(Pixels * 0.006); }

void SRCRoot::PlayLevel(int GameIndex)
{
	if (!Game.IsValid()) return;
	Game->ChooseLevel(GameIndex);
	Game->StartRun();
}

void SRCRoot::LastCheck()
{
	if (!Game.IsValid()) return;
	Game->Resume(); // Retry solo actúa en plena partida
	Game->Retry();
}

// ---------- ajustes de imagen ----------
void SRCRoot::ReadGraphics()
{
	const UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!User) return;
	Resolutions.Reset();
	UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
	Graphics.Resolution = Resolutions.AddUnique(User->GetScreenResolution());
	const EWindowMode::Type Window = User->GetFullscreenMode();
	Graphics.Window = Window == EWindowMode::Fullscreen ? 0 : Window == EWindowMode::WindowedFullscreen ? 1 : 2;
	const int32 Quality = User->GetOverallScalabilityLevel();
	Graphics.Quality = Quality < 0 ? 3 : FMath::Min(Quality, 3); // -1 = mezcla a medida
	Graphics.bVSync = User->IsVSyncEnabled();
}

void SRCRoot::ChangeGraphics(int Which, int Step)
{
	if (Which == 0) Graphics.Window = (Graphics.Window + Step + 3) % 3;
	else if (Which == 1) Graphics.Resolution = FMath::Clamp(Graphics.Resolution + Step, 0, FMath::Max(0, Resolutions.Num() - 1));
	else if (Which == 2) Graphics.Quality = FMath::Clamp(Graphics.Quality + Step, 0, 3);
	else Graphics.bVSync = !Graphics.bVSync;
}

void SRCRoot::ApplyGraphics()
{
	UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!User) return;
	if (Resolutions.IsValidIndex(Graphics.Resolution)) User->SetScreenResolution(Resolutions[Graphics.Resolution]);
	User->SetFullscreenMode(Graphics.Window == 0 ? EWindowMode::Fullscreen : Graphics.Window == 1 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	User->SetOverallScalabilityLevel(Graphics.Quality);
	User->SetVSyncEnabled(Graphics.bVSync);
	User->ApplySettings(false);
}
