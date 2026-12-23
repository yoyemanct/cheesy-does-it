#include "RCGame/RCRaceActor.h"

#include "CheesyDoesIt.h"
#include "Components/SceneComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCBurst.h"
#include "RCGame/RCDuelActor.h"
#include "RCGame/RCDuelInput.h"
#include "RCGame/RCGameMode.h"
#include "RCGame/RCLevelActor.h"
#include "RCGame/RCPawn.h"

static FString RouteFile(const FString& LevelId) { return FPaths::ProjectContentDir() / TEXT("Data/Rutas") / LevelId + TEXT(".txt"); }

ARCRaceActor::ARCRaceActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

bool ARCRaceActor::HasRoute(const FString& LevelId) { return FPaths::FileExists(RouteFile(LevelId)); }

void ARCRaceActor::EndPlay(const EEndPlayReason::Type Reason)
{
	Race.Reset(); // usa el mundo del nivel
	if (UGameInstance* Instance = GetGameInstance())
	{
		for (int32 Index = Extra.Num() - 1; Index >= 0; --Index)
		{
			if (Extra[Index]) Instance->RemoveLocalPlayer(Extra[Index]);
		}
	}
	if (Mice.Num() > 0 && IsValid(Mice[0]))
	{
		if (APlayerController* PC = Cast<APlayerController>(Mice[0]->GetController())) PC->HiddenActors.Reset(); // solo los llena la carrera
	}
	for (int32 Index = 1; Index < Mice.Num(); ++Index)
	{
		if (IsValid(Mice[Index])) Mice[Index]->Destroy();
	}
	Extra.Reset();
	Mice.Reset();
	Super::EndPlay(Reason);
}

// Reparto de la pantalla: el mismo que dibuja la interfaz. Unreal vuelve a usar SplitscreenInfo cada vez que coloca a los jugadores
void ARCRaceActor::Layout() const
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport || Views < 2) return;
	const auto Set = [this, Viewport](ESplitScreenType::Type Kind)
	{
		if (!Viewport->SplitscreenInfo.IsValidIndex(Kind)) return;
		TArray<FPerPlayerSplitscreenData>& Areas = Viewport->SplitscreenInfo[Kind].PlayerData;
		Areas.Reset();
		for (int32 View = 0; View < Views; ++View)
		{
			const rcui::Area Part = rcui::SplitArea(Views, View);
			Areas.Add(FPerPlayerSplitscreenData(Part.W, Part.H, Part.X, Part.Y));
		}
	};
	if (Views == 2)
	{
		Set(ESplitScreenType::TwoPlayer_Horizontal);
		Set(ESplitScreenType::TwoPlayer_Vertical);
	}
	else if (Views == 3)
	{
		Set(ESplitScreenType::ThreePlayer_FavorTop);
		Set(ESplitScreenType::ThreePlayer_FavorBottom);
		Set(ESplitScreenType::ThreePlayer_Vertical);
		Set(ESplitScreenType::ThreePlayer_Horizontal);
	}
	else Set(ESplitScreenType::FourPlayer_Grid);
}

bool ARCRaceActor::Begin(ARCGameMode* InGame, ARCLevelActor* InLevel, ARCBurst* InBurst, ARCPawn* First, const TSharedPtr<FRCDuelInput>& InInput, const FString& LevelId, const TArray<int32>& Skins, bool bEasy, int32 People)
{
	Game = InGame;
	Level = InLevel;
	Burst = InBurst;
	Input = InInput;
	Confetti = 0;
	Beep = 3;
	Greeted = 0;
	bWon = false;
	for (double& One : Home) One = 0;
	Random.Initialize(FMath::Rand());
	const auto Dice = [this]() { return FMath::Min(static_cast<double>(Random.FRand()), 0.999999); };
	const int32 Players = FMath::Clamp(Skins.Num(), 2, 4);
	Views = People > 0 ? FMath::Min(People, Players) : Players;

	FString Route;
	if (!FFileHelper::LoadFileToString(Route, *RouteFile(LevelId)))
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("[Carrera] falta la ruta de %s"), *LevelId);
		return false;
	}
	if (Mice.Num() == 0) Mice.Add(First);
	while (Mice.Num() < Players)
	{
		if (Mice.Num() >= Views) // la máquina corre sin vista propia
		{
			ARCPawn* Rival = GetWorld()->SpawnActor<ARCPawn>(First->GetClass());
			if (!Rival) return false;
			Mice.Add(Rival);
			continue;
		}
		FString Reason;
		ULocalPlayer* Local = GetGameInstance()->CreateLocalPlayer(Mice.Num(), Reason, true);
		ARCPawn* Mouse = Local && Local->PlayerController ? Cast<ARCPawn>(Local->PlayerController->GetPawn()) : nullptr;
		if (Local) Extra.Add(Local);
		if (!Mouse)
		{
			UE_LOG(LogCheesyDoesIt, Error, TEXT("[Carrera] no se pudo abrir la vista %d: %s"), Mice.Num() + 1, *Reason);
			return false;
		}
		Mice.Add(Mouse);
	}
	Layout();

	Race.Reset(); // antes de crear la nueva: al cerrarse limpia el mundo que comparten
	for (rc::Bit& Bit : Level->SimWorld.Bits) Bit.bGot = false;
	const size_t Total = static_cast<size_t>(Players);
	Race = MakeUnique<rc::Race>(Level->SimWorld, std::vector<rc::EWheel>(Total, rc::EWheel::Queso), std::vector<bool>(Total, bEasy), Dice);
	Feed.Begin(Players);
	Input->Begin(Players);
	Input->CloseSeats();

	Bots.clear();
	const std::string RouteText = TCHAR_TO_UTF8(*Route);
	UMaterialInterface* RingBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RCRing.M_RCRing"));
	for (int32 Player = 0; Player < Players; ++Player)
	{
		Bots.emplace_back(RouteText, Player, Dice);
		Mice[Player]->SetActorHiddenInGame(false);
		Mice[Player]->BuildRig(rc::EWheel::Queso, TEXT("queso"), RCNames::MouseId(Skins.IsValidIndex(Player) ? Skins[Player] : Player));
		Mice[Player]->Rig.Friend = nullptr;
		Mice[Player]->Follow.Reset(Race->Sims[static_cast<size_t>(Player)]->Yaw);
		if (Rings.IsValidIndex(Player)) continue;
		FRCFallback Shape;
		Shape.Shape = ERCBasic::Plane;
		Shape.Size = FVector(160, 160, 100);
		Shape.bShadow = false;
		if (RingBase)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(RingBase, this);
			Paint->SetVectorParameterValue(TEXT("Color"), ARCDuelActor::PlayerColor(Player));
			Shape.Material = Paint;
		}
		Rings.Add(RCAssets::AddBasic(this, Root, Shape));
	}
#if RC_PRUEBAS
	for (rc::Watch& One : Watches) One = rc::Watch();
#endif
	return true;
}

bool ARCRaceActor::IsBot(int32 Player) const { return !Input || !Input->Taken(Player); }

float ARCRaceActor::TopSpeed() const
{
	double Top = 0;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		const rc::Sim& S = *Race->Sims[static_cast<size_t>(Player)];
		if (!IsBot(Player) && S.bGround && S.State == rc::EState::Play) Top = FMath::Max(Top, FMath::Abs(S.V));
	}
	return static_cast<float>(Top);
}

float ARCRaceActor::TopCharge() const
{
	double Top = -1;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		if (!IsBot(Player) && Race->Sims[static_cast<size_t>(Player)]->bCharging) Top = FMath::Max(Top, Race->Sims[static_cast<size_t>(Player)]->Charge);
	}
	return static_cast<float>(Top);
}

void ARCRaceActor::Step(double Dt)
{
	std::vector<rc::Input> Orders;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		// el corredor lee aquí lo que le pasó en el paso anterior (si reapareció, busca otra vez su sitio): se vacía después, no antes
		std::vector<rc::Event>& Seen = Race->Sims[static_cast<size_t>(Player)]->Events;
		if (IsBot(Player))
		{
			Orders.push_back(Bots[static_cast<size_t>(Player)].Next(*Race, Player, Dt));
			Seen.clear();
		}
		else
		{
			Seen.clear();
			if (Input->TakeRetry(Player)) Race->Retry(Player);
			Orders.push_back(Input->ReadWheel(Player));
		}
	}
#if RC_PRUEBAS
	const size_t Known = Race->Events.size();
#endif
	Race->Step(Dt, Orders);
#if RC_PRUEBAS
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		bool bPushed = false;
		for (size_t Index = Known; Index < Race->Events.size(); ++Index) bPushed = bPushed || (Race->Events[Index].Type == rc::ERaceEvent::Stomp && Race->Events[Index].A == Player);
		Watches[Player].Step(*Race->Sims[static_cast<size_t>(Player)], 0, bPushed);
	}
	Watches[0].Movers(Level->SimWorld, Dt);
#endif

	const auto Here = [this](int32 Player) { const rc::Sim& S = *Race->Sims[static_cast<size_t>(Player)]; return RCConv::Position(S.X, S.Y, S.Z); };
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		rc::Sim& S = *Race->Sims[static_cast<size_t>(Player)];
		// lo que hacen los rivales de la máquina se ve, pero suena más bajo que lo de las personas
		const double Loud = IsBot(Player) ? 0.5 : 1.0;
		for (const rc::Event& Event : S.Events)
		{
			Mice[Player]->Rig.OnEvent(Event, S);
			switch (Event.Type)
			{
			case rc::EEvent::Charge:
				if (!IsBot(Player)) Game->Notify(ERCSound::Charge, 0, Here(Player));
				break;
			case rc::EEvent::Jump:
				if (!IsBot(Player)) Game->Notify(ERCSound::Jump, Event.Value, Here(Player));
				break;
			case rc::EEvent::Land:
			{
				FRCBurstParams Dust;
				Dust.Speed = 1 + Event.Value * 0.1;
				Dust.Up = 0.8;
				Burst->Emit(FMath::Min(10, static_cast<int32>(Event.Value * 1.2)), S.X, S.Y + 0.05, S.Z, Dust);
				Game->Notify(ERCSound::Land, Event.Value * Loud, Here(Player));
				break;
			}
			case rc::EEvent::Bump:
				Burst->Emit(4, S.X, S.Y + 0.5, S.Z, FRCBurstParams());
				Game->Notify(ERCSound::Bump, Event.Value * Loud, Here(Player));
				break;
			case rc::EEvent::Fall:
				Game->Notify(ERCSound::Fall, Loud, Here(Player));
				break;
			case rc::EEvent::Thud:
				Game->Notify(ERCSound::Thud, Event.Value * Loud, Here(Player));
				break;
			case rc::EEvent::Void:
				if (!IsBot(Player)) Game->Notify(ERCSound::Void, 1, Here(Player));
				break;
			case rc::EEvent::Check:
				if (!IsBot(Player) && S.bStarted) Game->Notify(ERCSound::Check, 1, Here(Player));
				break;
			case rc::EEvent::Bit:
			{
				const rc::Bit& Bit = Level->SimWorld.Bits[static_cast<size_t>(Event.Value)];
				FRCBurstParams Gold;
				Gold.Color = 1;
				Gold.Speed = 1.8;
				Gold.Up = 2.4;
				Gold.Gravity = 7;
				Gold.Size = 0.05;
				Burst->Emit(12, Bit.X, Bit.Y, Bit.Z, Gold);
				if (!IsBot(Player)) Game->Notify(ERCSound::Bit, 1, Here(Player));
				break;
			}
			case rc::EEvent::Respawn:
				Mice[Player]->Follow.Reset(S.Yaw);
				break;
			default: break;
			}
		}
	}
}

void ARCRaceActor::Frame(double Dt)
{
	Feed.Step(*Race, Dt);
	const FVector Here = RCConv::Position(Race->Sims[0]->X, Race->Sims[0]->Y, Race->Sims[0]->Z);
	// un toque por cada segundo de la cuenta atrás
	if (Race->T < 0 && Race->T > -Beep)
	{
		--Beep;
		Game->Notify(ERCSound::Button, 1, Here);
	}
	for (const rc::RaceEvent& Event : Race->Events)
	{
		switch (Event.Type)
		{
		case rc::ERaceEvent::Go: Game->Notify(ERCSound::Check, 1, Here); break;
		case rc::ERaceEvent::Finish:
			Mice[Event.A]->Rig.Gesture(rc::EGesture::Fist, 1);
			if (!bWon || !IsBot(Event.A)) Game->Notify(ERCSound::Goal, 1, Here);
			bWon = true;
			Confetti = 2.2;
			break;
		case rc::ERaceEvent::Stomp:
			Mice[Event.B]->Rig.Gesture(rc::EGesture::Flat, 0.75);
			Mice[Event.A]->Rig.Gesture(rc::EGesture::Fist, 0.6);
			break;
		default: break; // puestos, avisos y ayuda los cuenta la interfaz; el choque ya suena por la física
		}
	}
	Race->Events.clear();
}

void ARCRaceActor::UpdateVisuals(double Dt, double Time)
{
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		rc::Sim& S = *Race->Sims[static_cast<size_t>(Player)];
		const rc::Sim* Near = nullptr;
		double Best = 12; // solo se fijan en quien tienen cerca
		for (int32 Other = 0; Other < Count(); ++Other)
		{
			const rc::Sim& Q = *Race->Sims[static_cast<size_t>(Other)];
			const double Away = rc::Hypot(Q.X - S.X, Q.Z - S.Z);
			if (Other == Player || Away >= Best) continue;
			Best = Away;
			Near = &Q;
		}
		Mice[Player]->Rig.Friend = Near;
		if (!(Greeted & (1 << Player)) && Race->T > -2.6 + Player * 0.12)
		{
			Greeted |= 1 << Player;
			Mice[Player]->Rig.Gesture(rc::EGesture::Wave, 1.1);
		}
		Mice[Player]->UpdateRig(S, Dt, Time);
		if (S.bDone) Home[Player] += Dt;
		Mice[Player]->UpdateCamera(S, false, Dt, Time, FMath::Max(0.0, 2.2 - Home[Player]), 0);
#if RC_PRUEBAS
		const FVector Drawn = Mice[Player]->DrawnAt() / 100.0;
		Watches[Player].Drawn(S, Drawn.Y, Drawn.Z, -Drawn.X);
#endif
		// el anillo de color dice quién es; mientras está apagado, ese ratón no choca
		const double Ground = S.Support(S.X, S.Z, S.Y + 0.3);
		Rings[Player]->SetVisibility(Ground > -1e8 && !Race->Ghosted(Player), true);
		Rings[Player]->SetRelativeLocation(RCConv::Position(S.X, (Ground > -1e8 ? Ground : S.Y) + 0.03, S.Z));
		Rings[Player]->SetRelativeScale3D(FVector(S.bCharging ? 1 - 0.35 * S.Charge : 1.0));
	}
	// un rival pegado a la cámara taparía la pista: esa vista deja de dibujarlo; su anillo y su marca siguen
	for (int32 View = 0; View < Views; ++View)
	{
		APlayerController* PC = Cast<APlayerController>(Mice[View]->GetController());
		if (!PC) continue;
		const FVector Eye = Mice[View]->EyeLocation(), Own = Mice[View]->DrawnAt();
		for (int32 Other = 0; Other < Count(); ++Other)
		{
			if (Other == View) continue;
			const FVector Body = Mice[Other]->DrawnAt() + FVector(0, 0, 110);
			const bool bOut = PC->HiddenActors.Contains(Mice[Other]);
			// entre la cámara y el ratón propio, con holgura para que no parpadee
			const bool bBlocks = FMath::PointDistToSegment(Body, Eye, FMath::Lerp(Eye, Own, 0.6)) < (bOut ? 150 : 120);
			if (bBlocks == bOut) continue;
			if (bBlocks) PC->HiddenActors.Add(Mice[Other]);
			else PC->HiddenActors.Remove(Mice[Other]);
		}
	}
	if (Confetti <= 0 || Dt <= 0) return;
	Confetti -= Dt;
	if (FMath::FRand() >= 0.6f) return;
	const rc::Goal& Goal = Level->SimWorld.Finish;
	FRCBurstParams Paper;
	Paper.Color = 2 + FMath::RandRange(0, 4);
	Paper.Speed = 1.6;
	Paper.Up = 2;
	Paper.Gravity = 4;
	Paper.Life = 1.8;
	Burst->Emit(3, Goal.X + FMath::FRandRange(-1.5, 1.5), Goal.Y + 3.4, Goal.Z, Paper);
}

// Fracción de su propia vista; falso si queda detrás de la cámara o fuera del cuadro
bool ARCRaceActor::Project(int32 View, const FVector& At, rcui::Vec2& Out) const
{
	const APlayerController* PC = Cast<APlayerController>(Mice[View]->GetController());
	const ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
	FVector2D Whole(0, 0), Screen;
	if (!Local || !Local->ViewportClient) return false;
	Local->ViewportClient->GetViewportSize(Whole);
	const FVector2D Part = Whole * Local->Size;
	if (Part.X < 1 || Part.Y < 1 || !PC->ProjectWorldLocationToScreen(At, Screen, true)) return false;
	Out = {static_cast<float>(Screen.X / Part.X), static_cast<float>(Screen.Y / Part.Y)};
	return Out.X > 0 && Out.X < 1 && Out.Y > 0 && Out.Y < 1;
}

void ARCRaceActor::Fill(rcui::RaceView& Out) const
{
	if (!Race) return;
	Feed.Fill(*Race, Level->SimWorld, Out);
	Out.Views = Views;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		const rc::Sim& S = *Race->Sims[static_cast<size_t>(Player)];
		rcui::RacePlayer& Item = Out.Players[Player];
		if (Player >= Views) continue;
		Item.bMeter = Project(Player, RCConv::Position(S.X, S.Y + 1.3, S.Z), Item.Mouse) && Item.bMeter;
		const double Yaw = Mice[Player]->Follow.Yaw;
		if (Item.Charge >= 0 && !Project(Player, RCConv::Position(S.X + FMath::Cos(Yaw) * 0.95, S.Y + 1.5, S.Z + FMath::Sin(Yaw) * 0.95), Item.Ring)) Item.Charge = -1;
		for (int32 Other = 0; Other < Count(); ++Other)
		{
			const rc::Sim& Q = *Race->Sims[static_cast<size_t>(Other)];
			rcui::Vec2 At;
			if (Other != Player && Q.State != rc::EState::Void && Project(Player, RCConv::Position(Q.X, Q.Y + 2, Q.Z), At)) Item.Pins.push_back({Other, At});
		}
	}
}

#if RC_PRUEBAS
FString ARCRaceActor::WatchReport() const
{
	FString Text;
	for (int32 Player = 0; Player < Count(); ++Player) Text += FString::Printf(TEXT("%sraton %d %s"), Player ? TEXT(" || ") : TEXT(""), Player + 1, UTF8_TO_TCHAR(Watches[Player].Report().c_str()));
	return Text;
}
#endif
