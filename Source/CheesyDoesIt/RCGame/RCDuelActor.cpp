#include "RCGame/RCDuelActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCBurst.h"
#include "RCGame/RCDuelInput.h"
#include "RCGame/RCGameMode.h"
#include "RCGame/RCLevelActor.h"
#include "RCGame/RCPawn.h"
#include "RCUI/RCLang.h"

ARCDuelActor::ARCDuelActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

FLinearColor ARCDuelActor::PlayerColor(int32 Player)
{
	static const FColor Colors[MaxPlayers] = {FColor(0x24, 0xb3, 0xb8), FColor(0xef, 0x53, 0x40), FColor(0xff, 0xc6, 0x37), FColor(0xa9, 0x78, 0xf0)};
	return FLinearColor(Colors[FMath::Clamp(Player, 0, MaxPlayers - 1)]);
}

void ARCDuelActor::EndPlay(const EEndPlayReason::Type Reason)
{
	Duel.Reset(); // usa el mundo del nivel
	for (ARCPawn* Mouse : Mice)
	{
		if (IsValid(Mouse)) Mouse->Destroy();
	}
	Mice.Reset();
	Super::EndPlay(Reason);
}

void ARCDuelActor::Begin(ARCGameMode* InGame, ARCLevelActor* InLevel, ARCBurst* InBurst, const TSharedPtr<FRCDuelInput>& InInput, int32 Players, const TArray<int32>& Skins)
{
	Game = InGame;
	Level = InLevel;
	Burst = InBurst;
	Input = InInput;
	Players = FMath::Clamp(Players, 2, FMath::Min(MaxPlayers, static_cast<int32>(Level->Starts.size())));
	Confetti = Shake = 0;
	Random.Initialize(FMath::Rand());
	const auto Dice = [this]() { return static_cast<double>(Random.FRand()); };

	Duel.Reset(); // antes de crear la nueva: al cerrarse limpia el mundo que comparten
	Duel = MakeUnique<rc::Duel>(Level->SimWorld, Level->Arches, Level->Starts, std::vector<rc::EWheel>(static_cast<size_t>(Players), rc::EWheel::Queso), Dice);
	Bots.Reset();
	for (int32 Player = 0; Player < Players; ++Player) Bots.Add(rc::DuelBot(Player, Dice));
	for (int32 Index = 0; Index < static_cast<int32>(Level->Arches.size()); ++Index) Level->LightArch(Index, false);
	Input->Begin(Players);

	UMaterialInterface* RingBase = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RCRing.M_RCRing"));
	if (!RingBase) UE_LOG(LogCheesyDoesIt, Error, TEXT("Falta M_RCRing: ejecuta Content/Python/make_madrid_materials.py."));
	while (Mice.Num() < Players)
	{
		const int32 Player = Mice.Num();
		FActorSpawnParameters Spawn;
		Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ARCPawn* Mouse = GetWorld()->SpawnActor<ARCPawn>(ARCPawn::StaticClass(), FTransform::Identity, Spawn);
		Mouse->BuildRig(rc::EWheel::Queso, TEXT("queso"), RCNames::MouseId(Skins.IsValidIndex(Player) ? Skins[Player] : Player));
		Mice.Add(Mouse);

		FRCFallback Shape;
		Shape.Shape = ERCBasic::Plane;
		Shape.Size = FVector(160, 160, 100);
		Shape.bShadow = false;
		if (RingBase)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(RingBase, this);
			Paint->SetVectorParameterValue(TEXT("Color"), PlayerColor(Player));
			Shape.Material = Paint;
		}
		Rings.Add(RCAssets::AddBasic(this, Root, Shape));
	}
	for (int32 Player = 0; Player < Mice.Num(); ++Player)
	{
		Mice[Player]->Rig.Reset();
		Mice[Player]->Rig.FallShift = Player;
		Mice[Player]->Rig.Friend = nullptr;
		Mice[Player]->Rig.Mouse.Alive = rc::Life();
	}
	Greeted = PointThisRound = 0;

	Game->Say(Players == 2 ? RCTEXT("DuelTwo", "Un arco, dos ratones")
		: FText::Format(RCTEXT("DuelMore", "{0} arcos, {1} ratones"), Players - 1, Players), 1.6);
}

bool ARCDuelActor::IsBot(int32 Player) const { return !Input || !Input->Taken(Player); }

bool ARCDuelActor::IsDouble(int32 Player) const { return Duel && !Duel->bDone && Duel->Rules.Rematch > 0 && Duel->Missed[Player] >= Duel->Rules.Rematch; }

bool ARCDuelActor::AnyoneCharging() const
{
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		if (!IsBot(Player) && Duel->Sims[Player]->bCharging) return true;
	}
	return false;
}

float ARCDuelActor::TopCharge() const
{
	double Top = 0;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		if (!IsBot(Player) && Duel->Sims[Player]->bCharging) Top = FMath::Max(Top, Duel->Sims[Player]->Charge);
	}
	return static_cast<float>(Top);
}

FVector ARCDuelActor::TagPosition(int32 Player) const
{
	const rc::Sim& S = *Duel->Sims[Player];
	return RCConv::Position(S.X, S.Y + 2.35, S.Z);
}

void ARCDuelActor::Step(double Dt)
{
	std::vector<rc::Input> Orders;
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		if (IsBot(Player)) Orders.push_back(Bots[Player].Next(*Duel, Dt));
		else
		{
			double X = 0, Z = 0;
			bool bJump = false;
			Input->Read(Player, X, Z, bJump);
			Orders.push_back(rc::Steering(*Duel->Sims[Player], X, Z, bJump));
		}
	}
#if RC_PRUEBAS
	// -RCQuietos=1: los últimos no tocan nada, como quien suelta el mando
	static const int32 Quiet = [] { int32 N = 0; FParse::Value(FCommandLine::Get(), TEXT("RCQuietos="), N); return N; }();
	for (int32 Player = FMath::Max(0, Count() - Quiet); Player < Count(); ++Player) Orders[Player] = rc::Input();
#endif
	Duel->Step(Dt, Orders);
#if RC_PRUEBAS
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		bool bPushed = false;
		for (const rc::DuelEvent& Event : Duel->Events) bPushed = bPushed || (Event.Type == rc::EDuelEvent::Stomp && Event.A == Player);
		Watches[Player].Step(*Duel->Sims[Player], 0, bPushed);
	}
#endif
	HandleEvents();
}

#if RC_PRUEBAS
void ARCDuelActor::TestWin(int32 Player)
{
	if (!Duel || Player < 0 || Player >= Duel->Count()) return;
	Duel->Points[Player] = Duel->Rules.Target;
	Duel->Winner = Player;
	Duel->bDone = true;
	Duel->Events.push_back({rc::EDuelEvent::Win, Player});
}

FString ARCDuelActor::WatchReport() const
{
	FString Text;
	for (int32 Player = 0; Player < Count(); ++Player) Text += FString::Printf(TEXT("%sraton %d %s"), Player ? TEXT(" || ") : TEXT(""), Player + 1, UTF8_TO_TCHAR(Watches[Player].Report().c_str()));
	return Text;
}
#endif

void ARCDuelActor::HandleEvents()
{
	// la ronda puede cerrar por tiempo con arcos sin tomar: se apagan sin rasgueo, porque nadie puntuó
	const auto Darken = [this]()
	{
		int32 Left = 0;
		for (int32 Index = 0; Index < static_cast<int32>(Duel->Arches.size()); ++Index)
		{
			if (!Level->IsArchLit(Index)) continue;
			Level->LightArch(Index, false, false);
			++Left;
		}
#if RC_PRUEBAS
		if (Left) UE_LOG(LogCheesyDoesIt, Display, TEXT("[Partida] t=%.1f ronda %d cierra por tiempo: %d arcos sin tomar, apagados"), Duel->T, Duel->Round, Left);
#endif
	};
	const auto Here = [this](int32 Player) { const rc::Sim& S = *Duel->Sims[Player]; return RCConv::Position(S.X, S.Y, S.Z); };
	for (const rc::DuelEvent& Event : Duel->Events)
	{
		switch (Event.Type)
		{
		case rc::EDuelEvent::Open:
			for (const int Index : Duel->Lit) Level->LightArch(Index, true);
			Game->Notify(ERCSound::Check, 1, FVector::ZeroVector);
			break;
		case rc::EDuelEvent::Point:
		{
			const rc::Arch& Arch = Duel->Arches[static_cast<size_t>(Event.B)];
			Level->LightArch(Event.B, false);
			FRCBurstParams Gold;
			Gold.Color = 1;
			Gold.Speed = 2.2;
			Gold.Up = 3;
			Gold.Gravity = 6;
			Gold.Size = 0.07;
			Burst->Emit(16, Arch.X, Arch.Y + 1, Arch.Z, Gold);
			Game->Notify(ERCSound::Strum, Event.A + 1, Here(Event.A));
			Mice[Event.A]->Rig.Gesture(rc::EGesture::Fist, 1);
			PointThisRound |= 1 << Event.A;
			UE_LOG(LogCheesyDoesIt, Verbose, TEXT("[Partida] punto de %d (+%.0f)"), Event.A + 1, Event.Value);
			break;
		}
		case rc::EDuelEvent::Stomp:
			Game->Say(RCTEXT("Stomp", "¡Pisotón!"), 0.7);
			Shake = 0.1;
			Mice[Event.B]->Rig.Gesture(rc::EGesture::Flat, 0.75);
			Mice[Event.A]->Rig.Gesture(rc::EGesture::Fist, 0.6);
			break;
		case rc::EDuelEvent::Hit:
		{
			// el más lento de los dos se enoja, si no está en otra cosa
			const int32 Slow = Duel->Sims[Event.A]->V < Duel->Sims[Event.B]->V ? Event.A : Event.B;
			rc::PlayerRig& Rig = Mice[Slow]->Rig;
			if (Duel->Sims[Slow]->State == rc::EState::Play && Rig.Mouse.Alive.Gesture == rc::EGesture::None) Rig.Gesture(rc::EGesture::Angry, 0.9);
			break;
		}
		case rc::EDuelEvent::Tie:
			Game->Say(RCTEXT("DuelTie", "¡Empate! Un punto más"), 1.2);
			break;
		case rc::EDuelEvent::Close:
			Darken();
			for (int32 Player = 0; Player < Count(); ++Player)
			{
				if (!(PointThisRound & (1 << Player))) Mice[Player]->Rig.Gesture(rc::EGesture::Sad, 1.2);
			}
			PointThisRound = 0;
			break;
		case rc::EDuelEvent::Win:
			Darken();
			Game->Say(FText::Format(RCTEXT("DuelWin", "¡Gana el {0}!"), Event.A + 1), 4);
			Game->Notify(ERCSound::Goal, 1, Here(Event.A));
			Confetti = 3;
			for (int32 Player = 0; Player < Count(); ++Player)
			{
				if (Player != Event.A) Mice[Player]->Rig.Gesture(rc::EGesture::Clap, 9);
			}
			break;
		default:
			break;
		}
	}
	Duel->Events.clear();

	for (int32 Player = 0; Player < Count(); ++Player)
	{
		rc::Sim& S = *Duel->Sims[Player];
		for (const rc::Event& Event : S.Events)
		{
			Mice[Player]->Rig.OnEvent(Event, S);
			switch (Event.Type)
			{
			case rc::EEvent::Charge:
				if (!IsBot(Player)) Game->Notify(ERCSound::Charge, 0, Here(Player));
				break;
			case rc::EEvent::Jump: Game->Notify(ERCSound::Jump, Event.Value, Here(Player)); break;
			case rc::EEvent::Land:
			{
				FRCBurstParams Dust;
				Dust.Speed = 1 + Event.Value * 0.1;
				Dust.Up = 0.8;
				Burst->Emit(FMath::Min(10, static_cast<int32>(Event.Value * 1.2)), S.X, S.Y + 0.05, S.Z, Dust);
				Game->Notify(ERCSound::Land, Event.Value, Here(Player));
				if (Event.Value > 2 && S.Y > 0.3) Game->Notify(ERCSound::Tambourine, 1, Here(Player)); // cayó en una tarima
				break;
			}
			case rc::EEvent::Bump:
				Burst->Emit(4, S.X, S.Y + 0.5, S.Z, FRCBurstParams());
				Game->Notify(ERCSound::Bump, Event.Value, Here(Player));
				break;
			case rc::EEvent::Fall:
				Game->Notify(ERCSound::Fall, 1, Here(Player));
				break;
			case rc::EEvent::Thud: Game->Notify(ERCSound::Thud, Event.Value, Here(Player)); break;
			default: break;
			}
		}
		S.Events.clear();
	}
}

void ARCDuelActor::UpdateVisuals(double Dt, double Time)
{
	for (int32 Player = 0; Player < Count(); ++Player)
	{
		rc::Sim& S = *Duel->Sims[Player];
		const bool bWas = S.bDone;
		S.bDone = Duel->bDone && Duel->Winner == Player; // solo celebra quien gana
		// se miran entre ellos y se saludan al empezar
		const rc::Sim* Near = nullptr;
		double Best = 1e9;
		for (int32 Other = 0; Other < Count(); ++Other)
		{
			const rc::Sim& Q = *Duel->Sims[Other];
			const double Away = rc::Hypot(Q.X - S.X, Q.Z - S.Z);
			if (Other != Player && Away < Best)
			{
				Best = Away;
				Near = &Q;
			}
		}
		Mice[Player]->Rig.Friend = Near;
		if (!(Greeted & (1 << Player)) && Duel->T > 0.25 + Player * 0.12)
		{
			Greeted |= 1 << Player;
			Mice[Player]->Rig.Gesture(rc::EGesture::Wave, 1.1);
		}
		Mice[Player]->UpdateRig(S, Dt, Time);
		S.bDone = bWas;
#if RC_PRUEBAS
		const FVector At3 = Mice[Player]->DrawnAt() / 100.0;
		Watches[Player].Drawn(S, At3.Y, At3.Z, -At3.X);
#endif
		if (Mice[Player]->Rig.Frame.bMouseHit)
		{
			const rc::Vec3& At = Mice[Player]->Rig.Frame.MousePos;
			Burst->Emit(4, At.X, At.Y + 0.05, At.Z, FRCBurstParams());
		}
		const double Ground = S.Support(S.X, S.Z, S.Y + 0.3);
		Rings[Player]->SetRelativeLocation(RCConv::Position(S.X, (Ground > -9 ? Ground : 0.0) + 0.03, S.Z));
		Rings[Player]->SetRelativeScale3D(FVector(S.bCharging ? 1 - 0.35 * S.Charge : 1.0));
	}
	if (Confetti > 0 && Dt > 0 && Duel->Winner >= 0)
	{
		Confetti -= Dt;
		if (FMath::FRand() < 0.6f)
		{
			const rc::Sim& S = *Duel->Sims[Duel->Winner];
			FRCBurstParams Paper;
			Paper.Color = 2 + FMath::RandRange(0, 4);
			Paper.Speed = 1.6;
			Paper.Up = 2;
			Paper.Gravity = 4;
			Paper.Life = 1.6;
			Burst->Emit(3, S.X + FMath::FRandRange(-1.0, 1.0), S.Y + 3, S.Z, Paper);
		}
	}
}

void ARCDuelActor::PlaceCamera(ARCPawn* Viewer, double Dt, double Time)
{
	const double Away = FMath::Max(1.0, 1.6 / Viewer->ScreenAspect());
	const double Wobble = Shake > 0.002 ? FMath::Sin(Time * 70) * Shake : 0.0;
	Shake *= FMath::Exp(-9 * Dt);
	Viewer->FixedCamera(rc::CameraView{rc::Vec3{0, 12.6 * Away + Wobble, 17.5 * Away}, rc::Vec3{0, 1.1, -1.4}, 38});
}