#include "RCGame/RCGameMode.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCBurst.h"
#include "RCGame/RCDuelActor.h"
#include "RCGame/RCDuelInput.h"
#include "RCGame/RCRaceActor.h"
#include "RCGame/RCEnvironment.h"
#include "RCGame/RCValsActor.h"
#include "RCGame/RCLevelActor.h"
#include "RCGame/RCMenuScene.h"
#include "RCGame/RCPawn.h"
#include "RCGame/RCSaveGame.h"
#include "RCUI/RCLang.h"
#include "RCUI/SRCRoot.h"
#include "CheesyDoesIt.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif


// ---------- nombres ----------
namespace RCNames
{
	const TCHAR* LevelId(int32 Index)
	{
		static const TCHAR* const Ids[] = {TEXT("nubes"), TEXT("cocina"), TEXT("paris"), TEXT("cielo1"), TEXT("cielo2"), TEXT("cielo3"), TEXT("relojero"), TEXT("cueva"), TEXT("puerto"), TEXT("japon"), TEXT("china"), TEXT("abuela")};
		return Ids[FMath::Clamp(Index, 0, LevelCount - 1)];
	}

	const TCHAR* WheelId(int32 Index)
	{
		static const TCHAR* const Ids[] = {TEXT("queso"), TEXT("chapa"), TEXT("ficha"), TEXT("dona")};
		return Ids[FMath::Clamp(Index, 0, WheelCount - 1)];
	}

	const TCHAR* MouseId(int32 Index)
	{
		static const TCHAR* const Ids[] = {TEXT("blanco"), TEXT("canela"), TEXT("gris"), TEXT("cacao")};
		return Ids[FMath::Clamp(Index, 0, MouseCount - 1)];
	}

	// Los dos recorridos de prueba se parecen al video de referencia: solo salen con -RCTodos
	bool LevelShown(int32 Index)
	{
		const FString Id = LevelId(Index);
		if (Id != TEXT("nubes") && Id != TEXT("cocina")) return true;
#if !UE_BUILD_SHIPPING
		return FParse::Param(FCommandLine::Get(), TEXT("RCTodos"));
#else
		return false;
#endif
	}

	FText LevelName(int32 Index)
	{
		// [vals]
		if (Index == 3) return RCTEXT("LevelWaltz1", "El vals del cielo");
		if (Index == 4) return RCTEXT("LevelWaltz2", "El vals del cielo II");
		if (Index == 5) return RCTEXT("LevelWaltz3", "El vals del cielo III");
		if (Index == 6) return RCTEXT("LevelClock", "El relojero"); // [taller]
		if (Index == 7) return RCTEXT("LevelCave", "La cueva"); // [cueva]
		if (Index == 8) return RCTEXT("LevelHarbor", "El puerto de los cerros"); // [puerto]
		if (Index == 9) return RCTEXT("LevelJapan", "Japón al amanecer"); // [japon]
		if (Index == 10) return RCTEXT("LevelChina", "El dragón de papel"); // [china]
		if (Index == 11) return RCTEXT("LevelGrandma", "La cocina de la abuela"); // [abuela]
		// [/vals]
		if (Index == 2) return RCTEXT("LevelParis", "París sobre los tejados");
		return Index == 1 ? RCTEXT("LevelKitchen", "La cocina") : RCTEXT("LevelClouds", "Sobre las nubes");
	}

	FText LevelHint(int32 Index)
	{
		// [vals]
		if (Index == 3) return RCTEXT("LevelWaltz1Hint", "Rueda sobre un acordeón gigante");
		if (Index == 4) return RCTEXT("LevelWaltz2Hint", "Botones que se hunden bajo la aurora");
		if (Index == 5) return RCTEXT("LevelWaltz3Hint", "Solo para expertos: llega antes que el sol");
		if (Index == 6) return RCTEXT("LevelClockHint", "Péndulos, engranajes y un vals a medianoche"); // [taller]
		if (Index == 7) return RCTEXT("LevelCaveHint", "La casa de Miga: aprende a rodar y a saltar"); // [cueva]
		if (Index == 8) return RCTEXT("LevelHarborHint", "Sigue la luz del faro"); // [puerto]
		if (Index == 9) return RCTEXT("LevelJapanHint", "Cañas que hacen toc y un gato muy grande"); // [japon]
		if (Index == 10) return RCTEXT("LevelChinaHint", "Su lomo no se queda quieto"); // [china]
		if (Index == 11) return RCTEXT("LevelGrandmaHint", "Lluvia, pan tostado y un vals en la radio"); // [abuela]
		if (Index == 2) return RCTEXT("LevelParisHint", "Un gato, un globo y un gramófono gigante");
		// [/vals]
		return Index == 1 ? RCTEXT("LevelKitchenHint", "Libros, ollas y una torta") : RCTEXT("LevelCloudsHint", "Tablones, saltos y péndulos");
	}

	FText WheelName(int32 Index)
	{
		switch (Index)
		{
		case 1: return RCTEXT("WheelCap", "Chapa");
		case 2: return RCTEXT("WheelChip", "Ficha");
		case 3: return RCTEXT("WheelDonut", "Dona");
		default: return RCTEXT("WheelCheese", "Queso");
		}
	}

	FText WheelHint(int32 Index)
	{
		switch (Index)
		{
		case 1: return RCTEXT("WheelCapHint", "Rápida y nerviosa");
		case 2: return RCTEXT("WheelChipHint", "Salta más alto");
		case 3: return RCTEXT("WheelDonutHint", "Lenta y estable");
		default: return RCTEXT("WheelCheeseHint", "Equilibrada");
		}
	}

	FText MouseName(int32 Index)
	{
		switch (Index)
		{
		case 1: return RCTEXT("MouseCinnamon", "Canela");
		case 2: return RCTEXT("MouseSmoke", "Humo");
		case 3: return RCTEXT("MouseCocoa", "Cacao");
		default: return RCTEXT("MouseCrumb", "Miga");
		}
	}

	FText Time(double Seconds)
	{
		const int32 Cents = FMath::FloorToInt32(FMath::Max(0.0, Seconds) * 100 + 1e-6);
		return FText::FromString(FString::Printf(TEXT("%d:%02d.%02d"), Cents / 6000, Cents / 100 % 60, Cents % 100));
	}
}

// ---------- arranque ----------
ARCGameMode::ARCGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ARCPawn::StaticClass();

	static ConstructorHelpers::FObjectFinder<UObject> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UObject> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UObject> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UObject> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UObject> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CookReferences = {Cube.Object, Sphere.Object, Cylinder.Object, Plane.Object, Material.Object};
}

bool ARCGameMode::Prepare()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	Pawn = PC ? Cast<ARCPawn>(PC->GetPawn()) : nullptr;
	if (!Pawn || !World->GetGameViewport()) return false;

	Save = Cast<URCSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot(), 0));
	if (!Save) Save = Cast<URCSaveGame>(UGameplayStatics::CreateSaveGameObject(URCSaveGame::StaticClass()));
	RCLang::Choose(Save->Language);
	Save->LevelIndex = FMath::Clamp(Save->LevelIndex, 0, RCNames::LevelCount - 1);
	for (int32 Index = 0; Index < RCNames::LevelCount && !RCNames::LevelShown(Save->LevelIndex); ++Index)
	{
		if (RCNames::LevelShown(Index)) Save->LevelIndex = Index;
	}
	Save->WheelIndex = FMath::Clamp(Save->WheelIndex, 0, RCNames::WheelCount - 1);
	Save->MouseIndex = FMath::Clamp(Save->MouseIndex, 0, RCNames::MouseCount - 1);

#if RC_PRUEBAS
	int32 CaptureLevel = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCCapture="), CaptureLevel))
	{
		CaptureStep = 0;
		bUnattended = true;
		Save->LevelIndex = FMath::Clamp(CaptureLevel, 0, RCNames::LevelCount - 1); // solo en memoria
		if (!FParse::Value(FCommandLine::Get(), TEXT("RCCaptureDir="), CaptureDir)) CaptureDir = FPaths::ProjectSavedDir() / TEXT("Capturas");
	}
	FString SweepFile;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCLightSweep="), SweepFile) && FFileHelper::LoadFileToStringArray(SweepLines, *SweepFile))
	{
		SweepLines.RemoveAll([](const FString& Line) { return Line.TrimStartAndEnd().IsEmpty(); });
		bUnattended = true;
		int32 Level = 0;
		FParse::Value(FCommandLine::Get(), TEXT("RCLevel="), Level);
		Save->LevelIndex = FMath::Clamp(Level, 0, RCNames::LevelCount - 1);
		FParse::Value(FCommandLine::Get(), TEXT("RCCaptureDir="), CaptureDir);
	}
	FString ScriptPath;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCScript="), ScriptPath))
	{
		bUnattended = true;
		if (IFileManager::Get().DirectoryExists(*ScriptPath))
		{
			IFileManager::Get().FindFiles(ScriptFiles, *(ScriptPath / TEXT("*.txt")), true, false);
			ScriptFiles.Sort();
			for (FString& File : ScriptFiles) File = ScriptPath / File;
		}
		else ScriptFiles.Add(ScriptPath);
		if (!FParse::Value(FCommandLine::Get(), TEXT("RCScriptOut="), ScriptOut)) ScriptOut = FPaths::ProjectSavedDir() / TEXT("Guiones/motor");
		CaptureDir = ScriptOut;
		FParse::Value(FCommandLine::Get(), TEXT("RCSpeed="), ScriptSpeed);
		FParse::Value(FCommandLine::Get(), TEXT("RCPauseAt="), PauseAt);
		FParse::Value(FCommandLine::Get(), TEXT("RCVistas="), SplitViews);
		FParse::Value(FCommandLine::Get(), TEXT("RCVistasFoto="), SplitPhoto);
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("RCCarrera="), RacePlayers))
	{
		bUnattended = true;
		RacePlayers = FMath::Clamp(RacePlayers, 2, 4);
		if (!FParse::Value(FCommandLine::Get(), TEXT("RCCaptureDir="), CaptureDir)) CaptureDir = FPaths::ProjectSavedDir() / TEXT("Capturas");
		FParse::Value(FCommandLine::Get(), TEXT("RCCarreras="), RaceGames);
		FString Shots;
		TArray<FString> Parts;
		FParse::Value(FCommandLine::Get(), TEXT("RCCarreraFotos="), Shots);
		Shots.ParseIntoArray(Parts, TEXT("/"));
		for (const FString& Part : Parts) RaceShots.Add(FCString::Atod(*Part));
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("RCDuel="), DuelPlayers))
	{
		bUnattended = true;
		FParse::Value(FCommandLine::Get(), TEXT("RCDuelGames="), DuelGames);
		FParse::Value(FCommandLine::Get(), TEXT("RCSpeed="), ScriptSpeed);
		if (!FParse::Value(FCommandLine::Get(), TEXT("RCCaptureDir="), CaptureDir)) CaptureDir = FPaths::ProjectSavedDir() / TEXT("Capturas");
		FString Shots;
		TArray<FString> Parts;
		FParse::Value(FCommandLine::Get(), TEXT("RCDuelShots="), Shots);
		Shots.ParseIntoArray(Parts, TEXT("/"));
		for (const FString& Part : Parts) DuelShots.Add(FCString::Atod(*Part));
		if (FParse::Param(FCommandLine::Get(), TEXT("RCDuelKeys"))) DuelStage = 0;
		FString Lights;
		if (FParse::Value(FCommandLine::Get(), TEXT("RCDuelLights="), Lights) && FFileHelper::LoadFileToStringArray(DuelLights, *Lights) && DuelLights.Num() > 0) RCLight::Set(DuelLights[0]);
	}
	FString UiFile;
	if (FParse::Value(FCommandLine::Get(), TEXT("RCUi="), UiFile) && FFileHelper::LoadFileToStringArray(UiLines, *UiFile))
	{
		bUnattended = true;
		if (!FParse::Value(FCommandLine::Get(), TEXT("RCCaptureDir="), CaptureDir)) CaptureDir = FPaths::ProjectSavedDir() / TEXT("Capturas");
	}
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guardado] volumenes %.1f/%.1f/%.1f"), Save->MasterVolume, Save->MusicVolume, Save->SfxVolume);
#endif

	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	LevelActor = World->SpawnActor<ARCLevelActor>(ARCLevelActor::StaticClass(), FTransform::Identity, Spawn);
	Environment = World->SpawnActor<ARCEnvironment>(ARCEnvironment::StaticClass(), FTransform::Identity, Spawn);
	Vals = World->SpawnActor<ARCVals>(ARCVals::StaticClass(), FTransform::Identity, Spawn); // [vals]
	Burst = World->SpawnActor<ARCBurst>(ARCBurst::StaticClass(), FTransform::Identity, Spawn);
	MenuScene = World->SpawnActor<ARCMenuScene>(ARCMenuScene::StaticClass(), FTransform::Identity, Spawn);
	if (!LevelActor || !Environment || !Vals || !Burst)
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("No se pudieron crear los actores del juego."));
		return false;
	}
	// los cuadros van en el Tick de este modo de juego, después de leer los controles
	AddTickPrerequisiteActor(PC);

	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>())
	{
		Audio->SetVolumes(Save->MasterVolume, Save->MusicVolume, Save->SfxVolume);
		Audio->Start();
	}
#if RC_PRUEBAS
	if (FParse::Param(FCommandLine::Get(), TEXT("RCVolStep")))
	{
		ChangeVolume(0, -1);
		ChangeVolume(1, -3);
		ChangeVolume(2, -2);
	}
#endif
	TuneGraphics();
	LoadLevel();
	BuildRig();
	NewRun();

	SAssignNew(Interface, SRCRoot).Game(this);
	World->GetGameViewport()->AddViewportWidgetContent(Interface.ToSharedRef(), 10);
	AppActiveHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &ARCGameMode::OnAppActive);
	DuelInput = MakeShared<FRCDuelInput>();
	DuelInput->OnStart = [this]() { DuelStartButton(); };
	FSlateApplication::Get().RegisterInputPreProcessor(DuelInput);
	bReady = true;
	SetMode(ERCMode::Menu);
	return true;
}

void ARCGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AppActiveHandle.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(AppActiveHandle);
	}
	if (DuelInput.IsValid())
	{
		DuelInput->OnStart = nullptr;
		if (FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(DuelInput);
		DuelInput.Reset();
	}
	if (Interface.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr) Viewport->RemoveViewportWidgetContent(Interface.ToSharedRef());
		Interface.Reset();
	}
	Sim.Reset();
	Super::EndPlay(Reason);
}

void ARCGameMode::OnAppActive(bool bActive)
{
#if RC_PRUEBAS
	if (bUnattended) return;
#endif
	if (!bActive) PauseRun();
}

// ---------- partida ----------
// La primera vez que se abre: Unreal mide el PC (cerca de un segundo) y se parte en la calidad que aguanta. Después manda lo que se elija en Opciones
void ARCGameMode::TuneGraphics()
{
	UGameUserSettings* User = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (GIsEditor || !User || Save->bTuned) return;
#if RC_PRUEBAS
	if (bUnattended && !FParse::Param(FCommandLine::Get(), TEXT("RCMedirPC"))) return; // las pruebas fijan su calidad
#endif
	User->RunHardwareBenchmark();
	// un solo nivel para todo, como en Opciones: el del apartado más justo de los que dependen de la tarjeta gráfica
	const int32 Level = FMath::Clamp(FMath::Min3(User->GetShadowQuality(), User->GetGlobalIlluminationQuality(), User->GetPostProcessingQuality()), 0, 2); // Épica solo a mano: aquí baja París de 88 a 66 fps
	User->SetOverallScalabilityLevel(Level);
	User->ApplySettings(false);
	Save->bTuned = true;
	SaveNow();
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Imagen] calidad inicial %d (procesador %.0f, tarjeta %.0f)"), Level, User->GetLastCPUBenchmarkResult(), User->GetLastGPUBenchmarkResult());
}

void ARCGameMode::LoadLevel()
{
	Sim.Reset(); // apunta al mundo del nivel que se va a borrar
	LevelActor->Load(RCNames::LevelId(Save->LevelIndex));
	Vals->Load(RCNames::LevelId(Save->LevelIndex), *LevelActor); // [vals]
	Environment->Apply(Save->LevelIndex == 2 ? ERCAmbience::Paris : Save->LevelIndex == 1 ? ERCAmbience::Kitchen : ERCAmbience::Clouds);
	Environment->ApplySky(Vals->SkyName()); // [vals]
}

void ARCGameMode::BuildRig()
{
	Pawn->BuildRig(static_cast<rc::EWheel>(Save->WheelIndex), RCNames::WheelId(Save->WheelIndex), RCNames::MouseId(Save->MouseIndex));
}

void ARCGameMode::MouseHome()
{
	bWasBack = bAirJump = bAirSqueak = false;
	Pawn->Rig.Reset();
}

void ARCGameMode::NewRun()
{
	for (rc::Bit& Bit : LevelActor->SimWorld.Bits) Bit.bGot = false;
	LevelActor->SimWorld.Sims.clear();
	Sim = MakeUnique<rc::Sim>(LevelActor->SimWorld, static_cast<rc::EWheel>(Save->WheelIndex), Save->bEasy);
	Accumulator = 0;
	ConfettiTime = 0;
	FinishIn = -1;
	LostIn = 0;
	MessageTime = 0;
	FadeTarget = 0.f;
	Pawn->Follow.Reset(Sim->Yaw);
	MouseHome();
}

void ARCGameMode::SetMode(ERCMode NewMode)
{
	Mode = NewMode;
	if (DuelInput.IsValid()) DuelInput->SetState(!Duel && !Race ? FRCDuelInput::EState::Off : Mode == ERCMode::Play ? FRCDuelInput::EState::Playing : Mode == ERCMode::Pause ? FRCDuelInput::EState::Paused : FRCDuelInput::EState::Off);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	if (Mode == ERCMode::Play)
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
	else if (Interface.IsValid())
	{
		FInputModeUIOnly Input;
		Input.SetWidgetToFocus(Interface);
		Input.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(Input);
		PC->SetShowMouseCursor(true);
		Interface->FocusFirst(Mode);
	}
}

void ARCGameMode::StartDuel(int32 Players)
{
	EndRace();
	if (!Duel)
	{
		Sim.Reset(); // apunta al mundo del nivel que se va a borrar
		LevelActor->Load(TEXT("madrid"));
		Vals->Load(TEXT("madrid"), *LevelActor); // [vals] quita lo del nivel anterior
		if (!LevelActor->bDuel || LevelActor->Arches.empty() || LevelActor->Starts.size() < 2)
		{
			UE_LOG(LogCheesyDoesIt, Error, TEXT("Content/Data/madrid.json no sirve para una partida."));
			LoadLevel();
			NewRun();
			return;
		}
		Environment->Apply(ERCAmbience::Madrid);
		Pawn->SetActorHiddenInGame(true);
		Duel = GetWorld()->SpawnActor<ARCDuelActor>();
	}
	Accumulator = 0;
	FinishIn = -1;
	FadeTarget = 0.f;
	Duel->Begin(this, LevelActor, Burst, DuelInput, Players, DuelMice);
	if (DuelDevices.Num() > 0 && DuelInput.IsValid()) DuelInput->Assign(DuelDevices);
	SetMode(ERCMode::Play);
}

// INTERFAZ: la sala ya decidió quién juega, con qué control y con qué ratón. La revancha repite el mismo reparto.
void ARCGameMode::StartFriends(const std::vector<rcui::Seat>& Line)
{
	DuelMice.Reset();
	DuelDevices.Reset();
	for (const rcui::Seat& Seat : Line)
	{
		DuelMice.Add(Seat.Mouse);
		DuelDevices.Add(Seat.State == rcui::Seat::EState::Free ? FRCDuelInput::Machine : Seat.Device);
	}
	StartDuel(DuelMice.Num());
}

void ARCGameMode::FillDuel(rcui::DuelView& Out) const
{
	if (!Duel || Duel->Count() == 0) return;
	const rc::Duel* Rules = Duel->Rules();
	Out.bActive = true;
	Out.bDone = Duel->IsDone();
	Out.Target = Rules ? Rules->Rules.Target : 5;
	Out.Winner = Rules ? Rules->Winner : -1;
	for (int32 Player = 0; Player < Duel->Count(); ++Player)
	{
		rcui::DuelPlayer Item;
		Item.Name = TCHAR_TO_UTF8(*RCNames::MouseName(DuelMice.IsValidIndex(Player) ? DuelMice[Player] : Player).ToString());
		Item.Points = Duel->Points(Player);
		Item.bDouble = Duel->IsDouble(Player);
		FVector2D At;
		Item.bPin = DuelTag(Player, At);
		if (Item.bPin) Item.Pin = {static_cast<float>(At.X), static_cast<float>(At.Y)};
		Out.Players.push_back(Item);
	}
}

bool ARCGameMode::CanRace(int32 LevelIndex) const { return ARCRaceActor::HasRoute(RCNames::LevelId(LevelIndex)); }

// La sala ya decidió quién corre, con qué control y con qué ratón
void ARCGameMode::StartRace(const std::vector<rcui::Seat>& Line, int32 LevelIndex)
{
	if (Line.size() < 2 || !CanRace(LevelIndex)) return;
	DuelMice.Reset();
	DuelDevices.Reset();
	for (const rcui::Seat& Seat : Line)
	{
		DuelMice.Add(Seat.Mouse);
		DuelDevices.Add(Seat.State == rcui::Seat::EState::Free ? FRCDuelInput::Machine : Seat.Device);
	}
	if (Duel)
	{
		Duel->Destroy();
		Duel = nullptr;
	}
	EndRace(); // puede cambiar la cantidad de vistas
	Save->LevelIndex = LevelIndex;
	LoadLevel(); // mundo recién cargado: las piezas móviles parten siempre igual
	Race = GetWorld()->SpawnActor<ARCRaceActor>();
	BeginRace();
}

void ARCGameMode::BeginRace()
{
	Accumulator = 0;
	FinishIn = -1;
	ConfettiTime = 0;
	MessageTime = 0;
	Fade = FadeTarget = 0.f;
	int32 People = 0; // solo ellas tienen vista; la sala las manda primero
	for (const int32 Device : DuelDevices) People += Device != FRCDuelInput::Machine ? 1 : 0;
	if (!Race->Begin(this, LevelActor, Burst, Pawn, DuelInput, RCNames::LevelId(Save->LevelIndex), DuelMice, Save->bEasy, People))
	{
		ToMenu();
		return;
	}
	if (DuelDevices.Num() > 0 && DuelInput.IsValid()) DuelInput->Assign(DuelDevices);
	SetMode(ERCMode::Play);
}

void ARCGameMode::EndRace()
{
	if (!Race) return;
	Race->Destroy();
	Race = nullptr;
	BuildRig(); // el primer ratón vuelve a ser el elegido en «Rueda y ratón»
}

void ARCGameMode::FillRace(rcui::RaceView& Out) const
{
	if (!Race || Race->Count() == 0) return;
	Race->Fill(Out);
	Out.Where = TCHAR_TO_UTF8(*RCNames::LevelName(Save->LevelIndex).ToString());
	for (int32 Player = 0; Player < Race->Count(); ++Player)
	{
		rcui::RacePlayer& Item = Out.Players[Player];
		Item.Name = TCHAR_TO_UTF8(*RCNames::MouseName(DuelMice.IsValidIndex(Player) ? DuelMice[Player] : Player).ToString());
		Item.Device = DuelDevices.IsValidIndex(Player) ? DuelDevices[Player] : FRCDuelInput::Machine;
		if (Race->IsBot(Player)) Item.bMeter = false; // a la máquina no se le enseñan teclas
	}
}

void ARCGameMode::RaceTick(double RealDt)
{
	double Dt = FMath::Min(RealDt, 0.05);
	if (Mode == ERCMode::Play || Mode == ERCMode::End)
	{
		Accumulator += Dt;
		while (Accumulator >= rc::FixedDt)
		{
			Race->Step(rc::FixedDt);
			Accumulator -= rc::FixedDt;
		}
		Race->Frame(Dt);
		if (Mode == ERCMode::Play && Race->IsDone())
		{
			if (FinishIn < 0) FinishIn = 2.5;
			else if ((FinishIn -= Dt) <= 0)
			{
				FinishIn = -1;
				SetMode(ERCMode::End);
			}
		}
	}
	else Dt = 0;
	Clock += Dt;
	Race->UpdateVisuals(Dt, Clock);
	Burst->Update(Dt);
	LevelActor->UpdateVisuals(Clock);
	Vals->Update(Race->WorldTime(), Pawn->EyeLocation(), Mode == ERCMode::Play); // [vals] con el reloj de la física
	MessageTime = FMath::Max(0.0, MessageTime - Dt);

	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>())
	{
		const float Charge = Race->TopCharge();
		FRCAudioFrame Frame;
		Frame.bPaused = Mode == ERCMode::Pause;
		Frame.MaxSpeed = static_cast<float>(rc::GetWheel(rc::EWheel::Queso).V);
		if (Mode == ERCMode::Play) Frame.Speed = Race->TopSpeed();
		Frame.Place = RCNames::LevelId(Save->LevelIndex); // música del lugar, al compás de la simulación
		if (Mode == ERCMode::Play) Frame.Time = Race->WorldTime();
		Frame.bCharging = Charge >= 0;
		Frame.Charge = FMath::Max(0.f, Charge);
		Audio->Update(Frame, static_cast<float>(RealDt));
	}
}

bool ARCGameMode::MenuStage() const
{
	return Mode == ERCMode::Menu && !Duel && !Race && MenuScene && MenuScene->IsReady() && FCString::Strcmp(RCNames::LevelId(Save->LevelIndex), TEXT("paris")) == 0;
}

void ARCGameMode::DuelStartButton()
{
	if (Mode == ERCMode::Play) PauseRun();
	else if (Mode == ERCMode::Pause && Interface.IsValid() && !Interface->InSettings()) Resume();
}

bool ARCGameMode::DuelTag(int32 Player, FVector2D& OutFraction) const
{
	const APlayerController* PC = Duel && Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || Player >= Duel->Count()) return false;
	FVector2D Screen;
	int32 Width = 0, Height = 0;
	PC->GetViewportSize(Width, Height);
	if (Width <= 0 || Height <= 0 || !PC->ProjectWorldLocationToScreen(Duel->TagPosition(Player), Screen)) return false;
	// en las esquinas de delante el ratón puede salirse un poco: su número se queda en el borde
	OutFraction = FVector2D(FMath::Clamp(Screen.X / Width, 0.025, 0.975), FMath::Clamp(Screen.Y / Height, 0.04, 0.96));
	return true;
}

void ARCGameMode::DuelTick(double RealDt)
{
	double Dt = FMath::Min(RealDt, 0.05);
#if RC_PRUEBAS
	Dt *= DuelPlayers > 0 ? ScriptSpeed : 1.0;
#endif
	if (Mode == ERCMode::Play || Mode == ERCMode::End)
	{
		Accumulator += Dt;
		while (Accumulator >= rc::FixedDt)
		{
			Duel->Step(rc::FixedDt);
			Accumulator -= rc::FixedDt;
		}
		if (Mode == ERCMode::Play && Duel->IsDone())
		{
			if (FinishIn < 0) FinishIn = 3;
			else if ((FinishIn -= Dt) <= 0)
			{
				FinishIn = -1;
				SetMode(ERCMode::End);
			}
		}
	}
	else Dt = 0;
	Clock += Dt;
	Duel->UpdateVisuals(Dt, Clock);
	Burst->Update(Dt);
	Duel->PlaceCamera(Pawn, Dt, Clock);
	Vals->Update(Clock, Pawn->EyeLocation(), false); // [plaza] aquí nada que choque se mueve: vale el reloj de la partida
	MessageTime = FMath::Max(0.0, MessageTime - Dt);
	Fade = FMath::FInterpConstantTo(Fade, 0.f, static_cast<float>(Dt), 3.6f);

	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>())
	{
		FRCAudioFrame Frame;
		Frame.bPaused = Mode == ERCMode::Pause;
		Frame.bCharging = Duel->AnyoneCharging();
		Frame.Charge = Duel->TopCharge();
		Frame.Place = TEXT("madrid");
		if (Mode == ERCMode::Play && Duel->Rules()) Frame.Time = Duel->Rules()->T;
		Audio->Update(Frame, static_cast<float>(RealDt));
	}
}

void ARCGameMode::StartRun()
{
	if (Race)
	{
		BeginRace();
		return;
	}
	if (Duel)
	{
		StartDuel(Duel->Count());
		return;
	}
	Restart();
	SetMode(ERCMode::Play);
}

void ARCGameMode::Restart()
{
	if (Duel || Race) return; // en la partida se empieza de nuevo desde la pausa
	NewRun();
	Say(RCTEXT("Go", "¡A rodar!"), 1.3);
}

void ARCGameMode::Retry()
{
	if (Race || Mode != ERCMode::Play || !Sim || Sim->bDone) return;
	if (LostIn > 0) Sim->Falls = LostFalls;
	else if (Sim->State == rc::EState::Play && !Sim->bGround && Sim->Y < Sim->CP.Y - 1) ++Sim->Falls;
	LostIn = 0;
	Sim->Spawn(rc::Respawn(Sim->CP));
	FadeTarget = 0.f;
	MouseHome();
	Pawn->Follow.Reset(Sim->Yaw);
}

void ARCGameMode::PauseRun()
{
	if (bReady && Mode == ERCMode::Play) SetMode(ERCMode::Pause);
}

void ARCGameMode::Resume()
{
	if (Mode == ERCMode::Pause) SetMode(ERCMode::Play);
}

void ARCGameMode::ToMenu()
{
	EndRace();
	if (Duel)
	{
		Duel->Destroy();
		Duel = nullptr;
		Pawn->SetActorHiddenInGame(false);
		LoadLevel();
	}
	NewRun();
	SetMode(ERCMode::Menu);
}

void ARCGameMode::NextLevel()
{
	ChooseLevel((Save->LevelIndex + 1) % RCNames::LevelCount);
	StartRun();
}

void ARCGameMode::Quit()
{
	SaveNow();
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

void ARCGameMode::ChooseLevel(int32 Index)
{
	if (Index == Save->LevelIndex) return;
	Save->LevelIndex = Index;
	LoadLevel();
	NewRun();
	SaveNow();
}

void ARCGameMode::ChooseWheel(int32 Index)
{
	Save->WheelIndex = Index;
	BuildRig();
	NewRun();
	SaveNow();
}

void ARCGameMode::ChooseMouse(int32 Index)
{
	Save->MouseIndex = Index;
	BuildRig();
	NewRun();
	SaveNow();
}

void ARCGameMode::ChooseEasy(bool bEasy)
{
	Save->bEasy = bEasy;
	NewRun();
	SaveNow();
}

void ARCGameMode::ChangeVolume(int32 Which, int32 Steps)
{
	float& Volume = Which == 0 ? Save->MasterVolume : Which == 1 ? Save->MusicVolume : Save->SfxVolume;
	Volume = FMath::Clamp(FMath::RoundToFloat(Volume * 10.f + Steps) / 10.f, 0.f, 1.f);
	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->SetVolumes(Save->MasterVolume, Save->MusicVolume, Save->SfxVolume);
	SaveNow();
}

void ARCGameMode::TurnMenuCamera(double Amount)
{
	if (Pawn && Mode == ERCMode::Menu) Pawn->Follow.Drag = rc::Clamp(Pawn->Follow.Drag + Amount, -2.6, 2.6);
}

void ARCGameMode::ChooseLanguage(const FString& Code)
{
	Save->Language = Code;
	SaveNow();
}

void ARCGameMode::ChooseMeter(int32 Value)
{
	Save->MeterMode = Value;
	SaveNow();
}

void ARCGameMode::ChooseShake(bool bOn)
{
	Save->bShake = bOn;
	SaveNow();
}

void ARCGameMode::ChooseHints(bool bOn)
{
	Save->bHints = bOn;
	SaveNow();
}

void ARCGameMode::ButtonSound()
{
	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->Play(ERCSound::Button);
}

FString ARCGameMode::SaveSlot() const
{
	FString Slot = TEXT("CheesyDoesIt");
#if RC_PRUEBAS
	FParse::Value(FCommandLine::Get(), TEXT("RCSaveSlot="), Slot); // para probar el guardado sin tocar la partida real
#endif
	return Slot;
}

void ARCGameMode::SaveNow()
{
#if RC_PRUEBAS
	if (bUnattended && SaveSlot() == TEXT("CheesyDoesIt")) return;
#endif
	if (Save && !UGameplayStatics::SaveGameToSlot(Save, SaveSlot(), 0)) UE_LOG(LogCheesyDoesIt, Warning, TEXT("No se pudo guardar la partida."));
}

FString ARCGameMode::BestKey(int32 LevelIndex) const
{
	return FString(RCNames::LevelId(LevelIndex)) + (Save->bEasy ? TEXT("") : TEXT(".real"));
}

double ARCGameMode::BestTime(int32 LevelIndex) const
{
	const double* Best = Save ? Save->BestTimes.Find(BestKey(LevelIndex)) : nullptr;
	return Best ? *Best : -1.0;
}

int32 ARCGameMode::BitsTotal() const { return LevelActor ? static_cast<int32>(LevelActor->SimWorld.Bits.size()) : 0; }

int32 ARCGameMode::BitsTaken() const
{
	int32 Count = 0;
	if (LevelActor)
	{
		for (const rc::Bit& Bit : LevelActor->SimWorld.Bits) Count += Bit.bGot ? 1 : 0;
	}
	return Count;
}

void ARCGameMode::Say(const FText& Text, double Seconds)
{
	MessageText = Text;
	MessageTime = Seconds;
}

void ARCGameMode::Finish()
{
	OldBest = BestTime(Save->LevelIndex);
	bRecord = OldBest < 0 || Sim->Time < OldBest;
	if (bRecord) Save->BestTimes.Add(BestKey(Save->LevelIndex), Sim->Time);
	int32& Bits = Save->BestBits.FindOrAdd(FString(RCNames::LevelId(Save->LevelIndex)));
	Bits = FMath::Max(Bits, BitsTaken());
	Save->LevelBits.Add(FString(RCNames::LevelId(Save->LevelIndex)), BitsTotal());
	SaveNow();
	SetMode(ERCMode::End);
}

void ARCGameMode::Notify(ERCSound Event, double Strength, const FVector& Location)
{
	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->Play(Event, static_cast<float>(Strength));
	OnGameEvent.Broadcast(Event, static_cast<float>(Strength), Location);
}

void ARCGameMode::HandleEvents()
{
	const TArray<rc::Event> Events(Sim->Events.data(), static_cast<int32>(Sim->Events.size()));
	Sim->Events.clear();
	const rc::Sim& S = *Sim;
	const FVector Here = RCConv::Position(S.X, S.Y, S.Z);
	for (const rc::Event& Event : Events)
	{
		Pawn->Rig.OnEvent(Event, S); // rebotes, sustos, caídas y alivio del ratón
		switch (Event.Type)
		{
		case rc::EEvent::Charge:
			Notify(ERCSound::Charge, 0, Here);
			break;
		case rc::EEvent::Jump:
			bAirJump = true;
			Notify(ERCSound::Jump, Event.Value, Here);
			break;
		case rc::EEvent::Land:
		{
			FRCBurstParams Dust;
			Dust.Speed = 1 + Event.Value * 0.12;
			Dust.Up = 0.9;
			Burst->Emit(FMath::Min(16, static_cast<int32>(Event.Value * 1.6)), S.X, S.Y + 0.05, S.Z, Dust);
			Pawn->Follow.Shake = Save->bShake ? FMath::Min(0.12, Event.Value * 0.01) : 0.0;
			Notify(ERCSound::Land, Event.Value, Here);
			break;
		}
		case rc::EEvent::Bump:
			Burst->Emit(6, S.X, S.Y + 0.5, S.Z, FRCBurstParams());
			Pawn->Follow.Shake = Save->bShake ? 0.08 : 0.0;
			Notify(ERCSound::Bump, Event.Value, Here);
			break;
		case rc::EEvent::Fall:
		{
			const int32 Which = S.Falls % 3;
			Say(Which == 0 ? RCTEXT("Ouch1", "¡Ay!") : Which == 1 ? RCTEXT("Ouch2", "¡Uy!") : RCTEXT("Ouch3", "¡Al suelo!"), 0.9);
			Notify(ERCSound::Fall, 1, Here);
			break;
		}
		case rc::EEvent::Thud:
			Notify(ERCSound::Thud, Event.Value, Here);
			break;
		case rc::EEvent::Lost:
			// en París no hay vuelta desde el faldón y el juego lo devuelve solo (UpdateLost); en los demás se avisa
			if (LevelActor->SimWorld.Drop <= 0) Say(RCTEXT("Lost", "Pulsa F (o X en el mando) para volver"), 2.6);
			break;
		case rc::EEvent::Void:
			FadeTarget = 1.f;
			Notify(ERCSound::Void, 1, Here);
			break;
		case rc::EEvent::Respawn:
			if (LostIn > 0) Sim->Falls = LostFalls; // cayó aún más abajo mientras esperaba: sigue siendo una sola caída
			LostIn = 0;
			[[fallthrough]];
		case rc::EEvent::GetUp:
			FadeTarget = 0.f;
			MouseHome();
			if (Event.Type == rc::EEvent::Respawn) Pawn->Follow.Reset(S.Yaw);
			break;
		case rc::EEvent::Bit:
		{
			const rc::Bit& Bit = LevelActor->SimWorld.Bits[static_cast<size_t>(Event.Value)];
			FRCBurstParams Gold;
			Gold.Color = 1;
			Gold.Speed = 1.8;
			Gold.Up = 2.4;
			Gold.Gravity = 7;
			Gold.Size = 0.05;
			Burst->Emit(12, Bit.X, Bit.Y, Bit.Z, Gold);
			Notify(ERCSound::Bit, 1, RCConv::Position(Bit.X, Bit.Y, Bit.Z));
			break;
		}
		case rc::EEvent::Check:
			if (S.bStarted) Say(RCTEXT("Checkpoint", "Punto de control"), 1.1);
			Notify(ERCSound::Check, 1, Here);
			break;
		case rc::EEvent::Goal:
			ConfettiTime = 2.2;
			FinishIn = 2.3;
			Say(RCTEXT("GoalReached", "¡Meta!"), 1.8);
			Notify(ERCSound::Goal, 1, Here);
			break;
		}
	}
}

// Donde caer ya no tiene vuelta (el faldón de los tejados de París), vuelve solo al último control y cuenta una caída
void ARCGameMode::UpdateLost(double Dt)
{
	if (Mode != ERCMode::Play || LevelActor->SimWorld.Drop <= 0 || Sim->bDone) return;
	if (LostIn <= 0)
	{
		if (!Sim->bGround || Sim->On < 0 || !LevelActor->SimWorld.Cols[static_cast<size_t>(Sim->On)].bLost || Sim->State == rc::EState::Void) return;
		if (Sim->State == rc::EState::Play) ++Sim->Falls; // tumbado ya se había contado
		LostIn = 0.75;
		LostFalls = Sim->Falls;
		Say(RCTEXT("RoofDown", "¡Tejado abajo!"), 0.9);
		return;
	}
	LostIn -= Dt;
	Sim->Falls = LostFalls;
	if (LostIn < 0.3) FadeTarget = 1.f;
	if (LostIn > 0) return;
	Sim->Spawn(rc::Respawn(Sim->CP));
	Sim->Events.push_back(rc::Event{rc::EEvent::Respawn, 0});
}

// El ratón chilla al darse vuelta y al irse al vacío sin haber saltado
void ARCGameMode::MouseSounds(double RealDt)
{
	SqueakWait -= RealDt;
	if (Sim->bGround) bAirJump = bAirSqueak = false;
	if (Mode != ERCMode::Play || Sim->State != rc::EState::Play) return;
	const FVector Here = RCConv::Position(Sim->X, Sim->Y, Sim->Z);
	const bool bBack = Sim->V < -0.35; // el mismo límite con el que RCRig gira al ratón
	if (bBack != bWasBack)
	{
		bWasBack = bBack;
		if (SqueakWait <= 0)
		{
			SqueakWait = 0.6;
			Notify(ERCSound::Mouse, 1, Here);
		}
	}
	if (!Sim->bGround && !bAirJump && !bAirSqueak && Sim->Air > 0.2 && Sim->Support(Sim->X, Sim->Z, Sim->Y) <= rc::NoSupport)
	{
		bAirSqueak = true;
		if (SqueakWait <= 0) Notify(ERCSound::Mouse, 1, Here); // si rebotó en el borde ya chilló al girarse
	}
}

void ARCGameMode::UpdateAudio(double RealDt)
{
	URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>();
	if (!Audio) return;
	FRCAudioFrame Frame;
	Frame.bPaused = Mode == ERCMode::Pause;
	Frame.MaxSpeed = static_cast<float>(Sim->K.V);
	if (Mode == ERCMode::Play && Sim->bGround) Frame.Speed = static_cast<float>(FMath::Abs(Sim->V));
	Frame.bCharging = (Mode == ERCMode::Play || Frame.bPaused) && Sim->bCharging;
	Frame.Charge = static_cast<float>(Sim->Charge);
	if (Mode != ERCMode::Menu) Frame.Place = RCNames::LevelId(Save->LevelIndex);
	if (Mode == ERCMode::Play) Frame.Time = Sim->T;
	Audio->Update(Frame, static_cast<float>(RealDt));
}

#if RC_PRUEBAS
// Shipping no escribe registro: cada resultado queda también en resumen.txt
static void TellTest(const FString& Dir, const FString& Text)
{
	FFileHelper::SaveStringToFile(Text + LINE_TERMINATOR, *(Dir / TEXT("resumen.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

// Cuadros de más de 30 ms: dónde y qué hacía el motor
static void TellHitch(const FString& Dir, const FString& Where, double RealDt)
{
	static int32 Swept = 0;
	static const FDelegateHandle Watch = FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { ++Swept; });
	static int32 Seen = 0;
	if (RealDt > 0.03) TellTest(Dir, FString::Printf(TEXT("tiron %s %.0f ms, desde el arranque=%.1f s, limpieza=%d, cargando=%d"), *Where, RealDt * 1000, FPlatformTime::Seconds() - GStartTime, Swept - Seen, GetNumAsyncPackages()));
	Seen = Swept;
}

void ARCGameMode::CaptureShot(const FString& Name)
{
	double Total = 0, Worst = 0;
	for (double Frame : CaptureFrames) Total += Frame;
	CaptureFrames.Sort();
	if (CaptureFrames.Num() > 0) Worst = CaptureFrames[FMath::Min(CaptureFrames.Num() - 1, CaptureFrames.Num() * 99 / 100)];
	const FString Full = FString(RCNames::LevelId(Save->LevelIndex)) + TEXT("_") + Name;
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] %s fps=%.1f fps1%%=%.1f cuadros=%d pos=(%.1f %.1f %.1f) estado=%d"), *Full,
		Total > 0 ? CaptureFrames.Num() / Total : 0.0, Worst > 0 ? 1.0 / Worst : 0.0, CaptureFrames.Num(), Sim->X, Sim->Y, Sim->Z, static_cast<int32>(Sim->State));
	FScreenshotRequest::RequestScreenshot(CaptureDir / Full + TEXT(".png"), true, false);
}

void ARCGameMode::ScriptStart()
{
	const FString& File = ScriptFiles[ScriptIndex];
	FString Text;
	std::string Error = "no se pudo leer";
	Script = MakeUnique<rc::Script>();
	if (!FFileHelper::LoadFileToString(Text, *File) || !Script->Load(TCHAR_TO_UTF8(*Text), Error))
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("[Guion] %s: %s"), *File, UTF8_TO_TCHAR(Error.c_str()));
		Script.Reset();
		return;
	}
	Save->LevelIndex = 0;
	for (int32 Index = 0; Index < RCNames::LevelCount; ++Index)
	{
		if (Script->Level == TCHAR_TO_UTF8(RCNames::LevelId(Index))) Save->LevelIndex = Index;
	}
	Save->WheelIndex = static_cast<int32>(Script->Wheel);
	Save->bEasy = Script->bEasy;
	FMath::RandInit(Script->Seed); // solo afecta a partículas: la física no usa azar
	FMath::SRandInit(Script->Seed);
	LoadLevel(); // mundo recién cargado: las piezas móviles parten siempre igual
	BuildRig();
	StartRun();
	Sim->T = Script->Phase;
	if (Script->bSpawn) Sim->Spawn(Script->SpawnAt);
	Pawn->Follow.Reset(Sim->Yaw);
	SplitStart();
	ScriptRows = rc::Script::Header();
	ScriptStep = ScriptFrameIndex = 0;
	ScriptAfter = 0;
	bScriptPhoto = false;
	CaptureFrames.Reset();
}

void ARCGameMode::ScriptEnd()
{
	const FString Name = FPaths::GetBaseFilename(ScriptFiles[ScriptIndex]);
	const bool bSaved = FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(ScriptRows.c_str())), *(ScriptOut / Name + TEXT(".csv")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	double Total = 0;
	for (double Frame : CaptureFrames) Total += Frame;
	CaptureFrames.Sort();
	const int32 Count = CaptureFrames.Num();
	const FString Result = FString::Printf(TEXT("%s t=%.2f meta=%d caidas=%d quesitos=%d fps=%.1f fps1%%=%.1f fpsmin=%.1f cuadros=%d guardado=%d vistas=%d"), *Name, ScriptStep * rc::FixedDt, Sim->bDone ? 1 : 0, Sim->Falls,
		BitsTaken(), Total > 0 ? Count / Total : 0.0, Count > 0 ? 1.0 / CaptureFrames[FMath::Min(Count - 1, Count * 99 / 100)] : 0.0, Count > 0 ? 1.0 / CaptureFrames.Last() : 0.0, Count, bSaved ? 1 : 0, 1 + Others.Num());
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guion] %s"), *Result);
	TellTest(ScriptOut, Result);
	SplitEnd();
	Script.Reset();
}

void ARCGameMode::SplitStart()
{
	for (rc::Watch& One : Watches) One = rc::Watch();
	FString File = ScriptFiles[ScriptIndex], Text;
	FParse::Value(FCommandLine::Get(), TEXT("RCVistasGuion="), File);
	for (int32 View = 1; View < FMath::Min(SplitViews, 4); ++View)
	{
		std::string Error;
		FString Reason;
		if (Others.Num() < View)
		{
			const ULocalPlayer* Player = GetGameInstance()->CreateLocalPlayer(View, Reason, true);
			FSplitMouse Mouse;
			Mouse.Pawn = Player && Player->PlayerController ? Cast<ARCPawn>(Player->PlayerController->GetPawn()) : nullptr;
			Others.Add(MoveTemp(Mouse));
		}
		FSplitMouse& Mouse = Others[View - 1];
		Mouse.Script = MakeUnique<rc::Script>();
		if (!Mouse.Pawn || !FFileHelper::LoadFileToString(Text, *File) || !Mouse.Script->Load(TCHAR_TO_UTF8(*Text), Error))
		{
			UE_LOG(LogCheesyDoesIt, Error, TEXT("[Guion] vista %d: %s %s"), View + 1, *Reason, UTF8_TO_TCHAR(Error.c_str()));
			Others.SetNum(View - 1);
			break;
		}
		Mouse.Sim = MakeUnique<rc::Sim>(LevelActor->SimWorld, static_cast<rc::EWheel>(Save->WheelIndex), Save->bEasy);
		// esperan su turno al lado de la salida
		rc::Respawn At = LevelActor->SimWorld.Start;
		At.X += View == 1 ? -1.3 : View == 2 ? 1.3 : -2.4;
		Mouse.Sim->Spawn(At);
		Mouse.Pawn->BuildRig(static_cast<rc::EWheel>(Save->WheelIndex), RCNames::WheelId(Save->WheelIndex), RCNames::MouseId(View % RCNames::MouseCount));
		Mouse.Pawn->Rig.Reset();
		Mouse.Pawn->Follow.Reset(Mouse.Sim->Yaw);
	}
	LevelActor->SimWorld.Sims.clear();
	if (Others.Num() == 0) return;
	LevelActor->SimWorld.Sims.push_back(Sim.Get());
	for (const FSplitMouse& Mouse : Others) LevelActor->SimWorld.Sims.push_back(Mouse.Sim.Get());
}

// Después del paso del primero, que es quien mueve las piezas del mundo
void ARCGameMode::SplitStep()
{
	for (int32 Index = 0; Index < Others.Num(); ++Index)
	{
		FSplitMouse& Mouse = Others[Index];
		Mouse.Sim->Events.clear();
		Mouse.Sim->Step(rc::FixedDt, ScriptStep * rc::FixedDt < 4.0 * (Index + 1) ? rc::Input() : Mouse.Script->Next(*Mouse.Sim, rc::FixedDt));
	}
	for (int32 Index = 0; Index < Others.Num(); ++Index) Watches[Index + 1].Step(*Others[Index].Sim, 0);
	Watches[0].Movers(LevelActor->SimWorld, rc::FixedDt);
}

void ARCGameMode::SplitFrame(double Dt)
{
	const auto Check = [](rc::Watch& One, const rc::Sim& S, const ARCPawn& Drawn)
	{
		const FVector At = Drawn.DrawnAt() / 100.0;
		One.Drawn(S, At.Y, At.Z, -At.X);
	};
	Check(Watches[0], *Sim, *Pawn);
	for (int32 Index = 0; Index < Others.Num(); ++Index)
	{
		const FSplitMouse& Mouse = Others[Index];
		Mouse.Pawn->UpdateRig(*Mouse.Sim, Dt, Clock);
		Mouse.Pawn->UpdateCamera(*Mouse.Sim, false, Dt, Clock, 0, 0);
		Check(Watches[Index + 1], *Mouse.Sim, *Mouse.Pawn);
	}
	if (SplitPhoto > 0 && Sim->Time >= SplitPhoto)
	{
		SplitPhoto = -1;
		FScreenshotRequest::RequestScreenshot(ScriptOut / FString::Printf(TEXT("vistas%d.png"), 1 + Others.Num()), false, false);
	}
}

void ARCGameMode::SplitEnd()
{
	for (int32 Mouse = 0; Mouse <= Others.Num(); ++Mouse)
	{
		const rc::Sim& S = Mouse ? *Others[Mouse - 1].Sim : *Sim;
		const FString Watched = FString::Printf(TEXT("vigilancia raton %d en z=%.0f, %d caidas: %s"), Mouse + 1, S.Z, S.Falls, UTF8_TO_TCHAR(Watches[Mouse].Report().c_str()));
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guion] %s"), *Watched);
		TellTest(ScriptOut, Watched);
	}
	LevelActor->SimWorld.Sims.clear();
}

void ARCGameMode::LightSweep(double RealDt)
{
#if WITH_EDITOR
	if (SweepIndex < 0 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { SweepTime = 0; return; }
#endif
	SweepTime += RealDt;
	if (SweepIndex < 0 ? SweepTime < 3 : SweepTime < 3.6)
	{
		if (SweepIndex < 0) return;
		if (SweepTime > 1.5 && !bSweepShot) CaptureFrames.Add(RealDt);
		if (SweepTime > 3.3 && !bSweepShot)
		{
			bSweepShot = true;
			FString Name, Pairs;
			SweepLines[SweepIndex % SweepLines.Num()].Split(TEXT(" "), &Name, &Pairs);
			CaptureShot(FString(SweepIndex < SweepLines.Num() ? TEXT("menu_") : TEXT("salida_")) + Name);
		}
		return;
	}
	SweepTime = 0;
	bSweepShot = false;
	CaptureFrames.Reset();
	if (++SweepIndex >= SweepLines.Num() * 2)
	{
		SweepLines.Reset();
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	if (SweepIndex == SweepLines.Num()) StartRun();
	FString Name, Pairs;
	SweepLines[SweepIndex % SweepLines.Num()].Split(TEXT(" "), &Name, &Pairs);
	RCLight::Set(Pairs);
	Environment->Apply(Save->LevelIndex == 2 ? ERCAmbience::Paris : Save->LevelIndex == 1 ? ERCAmbience::Kitchen : ERCAmbience::Clouds);
	Environment->ApplySky(Vals->SkyName()); // [vals]
}

void ARCGameMode::PauseTest(double RealDt)
{
	if (PauseAt < 0 || !Script || Script->Clock < PauseAt) return;
	PauseTime += RealDt;
	if (PauseStep == 0) { PauseStep = 1; PauseTime = 0; PauseRun(); }
	else if (PauseStep == 1 && PauseTime > 2)
	{
		PauseStep = 2;
		const FKeyEvent Enter(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(Enter);
		FSlateApplication::Get().ProcessKeyUpEvent(Enter);
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Pausa] tras pulsar el boton: jugando=%d"), Mode == ERCMode::Play ? 1 : 0);
	}
	else if (PauseStep == 2 && PauseTime > 4) { PauseStep = 3; Retry(); }
}

void ARCGameMode::DuelTest(double RealDt)
{
	if (DuelSettle < 3)
	{
#if WITH_EDITOR
		if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { DuelSettle = 0; return; }
#endif
		DuelSettle += RealDt;
		return;
	}
	if (!Duel) { StartDuel(DuelPlayers); return; }
	DuelTime += RealDt;
	if (DuelTime > 1) CaptureFrames.Add(RealDt);
	if (DuelTime > 1) TellHitch(CaptureDir, FString::Printf(TEXT("partida t=%.2f reloj=%.2f ronda=%d final=%d"), DuelTime, Duel->Rules()->T, Duel->Rules()->Round, Mode == ERCMode::End ? 1 : 0), RealDt);
	if (DuelShots.Num() > 0 && Duel->Rules()->T >= DuelShots[0])
	{
		static const bool bNoUi = FParse::Param(FCommandLine::Get(), TEXT("RCNoUi"));
		FScreenshotRequest::RequestScreenshot(CaptureDir / FString::Printf(TEXT("partida%d_%.0f.png"), DuelPlayers, DuelShots[0]), !bNoUi, false);
		DuelShots.RemoveAt(0);
	}
	else if (DuelLights.Num() > 1 && DuelShots.Num() > 0 && DuelShots.Num() < DuelLights.Num()) // un cuadro después de cada foto
	{
		DuelLights.RemoveAt(0);
		RCLight::Set(DuelLights[0]);
		Environment->Apply(ERCAmbience::Madrid);
	}
	if (DuelLights.Num() > 0 && DuelShots.Num() == 0 && Duel->Rules()->T > 14.5) UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
	if (DuelStage >= 0) { DuelKeys(RealDt); return; }
	static double FpsFor = 0; // -RCDuelFps=segundos: mide ese rato y cierra, termine o no la partida
	static const bool bFps = FParse::Value(FCommandLine::Get(), TEXT("RCDuelFps="), FpsFor);
	if (Mode != ERCMode::End && !(bFps && DuelTime > FpsFor)) return;
	if (bFps) DuelGames = 0;
	else if (DuelAfter < 1.5) // deja ver la pantalla final
	{
		if (DuelAfter == 0) CaptureFrames.RemoveAt(CaptureFrames.Num() - 1);
		const bool bShoot = DuelAfter < 0.8 && DuelAfter + RealDt >= 0.8;
		DuelAfter += RealDt;
		if (bShoot) FScreenshotRequest::RequestScreenshot(CaptureDir / FString::Printf(TEXT("partida%d_final.png"), Duel->Count()), true, false);
		return;
	}
	DuelAfter = 0;
	FString Score;
	int32 Falls = 0;
	for (int32 Player = 0; Player < Duel->Count(); ++Player)
	{
		Score += FString::Printf(TEXT("%s%d"), Player ? TEXT("-") : TEXT(""), Duel->Points(Player));
		Falls += Duel->Rules()->Sims[Player]->Falls;
	}
	double Total = 0;
	for (double Frame : CaptureFrames) Total += Frame;
	CaptureFrames.Sort();
	const int32 Count = CaptureFrames.Num();
	const FString Result = FString::Printf(TEXT("partida %d jugadores=%d gana=%d puntos=%s rondas=%d t=%.1f caidas=%d fps=%.1f fps1%%=%.1f fpsmin=%.1f"), ++DuelPlayed, Duel->Count(), Duel->Rules()->Winner + 1, *Score,
		Duel->Rules()->Round, Duel->Rules()->T, Falls, Total > 0 ? Count / Total : 0.0, Count > 0 ? 1.0 / CaptureFrames[FMath::Min(Count - 1, Count * 99 / 100)] : 0.0, Count > 0 ? 1.0 / CaptureFrames.Last() : 0.0);
	const FString Watched = FString::Printf(TEXT("vigilancia partida %d: %s"), DuelPlayed, *Duel->WatchReport());
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] %s"), *Result);
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] %s"), *Watched);
	TellTest(CaptureDir, Result);
	TellTest(CaptureDir, Watched);
	CaptureFrames.Reset();
	DuelTime = 0;
	if (DuelPlayed < DuelGames) { StartRun(); return; }
	DuelPlayers = 0;
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

void ARCGameMode::UiTest(double RealDt)
{
#if WITH_EDITOR
	if (UiIndex == 0 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) return;
#endif
	if ((UiWait -= RealDt) > 0) return;
	UiWait = 0.12; // cada orden en su cuadro, con tiempo para que la pantalla cambie
	if (UiIndex >= UiLines.Num())
	{
		UiLines.Reset();
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	FSlateApplication& App = FSlateApplication::Get();
	TArray<FString> Part;
	UiLines[UiIndex++].ParseIntoArrayWS(Part);
	if (Part.Num() == 0 || Part[0].StartsWith(TEXT("#"))) return;
	const FString Arg = Part.IsValidIndex(1) ? Part[1] : FString();
	const auto Send = [&App](const FString& Name, bool bDown, bool bUp)
	{
		const FKey Key(*Name);
		if (!Key.IsValid()) UE_LOG(LogCheesyDoesIt, Error, TEXT("[Interfaz] tecla desconocida: %s"), *Name);
		const FKeyEvent Event(Key, FModifierKeysState(), 0, false, 0, 0);
		if (bDown) App.ProcessKeyDownEvent(Event);
		if (bUp) App.ProcessKeyUpEvent(Event);
	};
	if (Part[0] == TEXT("espera")) UiWait = FCString::Atod(*Arg);
	else if (Part[0] == TEXT("foto"))
	{
		FScreenshotRequest::RequestScreenshot(CaptureDir / Arg + TEXT(".png"), true, false);
		UiWait = 0.6;
	}
	else if (Part[0] == TEXT("tecla")) Send(Arg, true, true);
	else if (Part[0] == TEXT("baja")) Send(Arg, true, false);
	else if (Part[0] == TEXT("sube")) Send(Arg, false, true);
	else if ((Part[0] == TEXT("mando") || Part[0] == TEXT("palanca")) && Part.Num() > 2)
	{
		const int32 Id = FCString::Atoi(*Arg);
		const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(Id);
		const FPlatformUserId User = FPlatformUserId::CreateFromInternalId(Id);
		IPlatformInputDeviceMapper::Get().Internal_MapInputDeviceToUser(Device, User, EInputDeviceConnectionState::Connected);
		if (Part[0] == TEXT("mando"))
		{
			App.OnControllerButtonPressed(FName(*Part[2]), User, Device, false);
			App.OnControllerButtonReleased(FName(*Part[2]), User, Device, false);
		}
		else
		{
			App.OnControllerAnalog(EKeys::Gamepad_LeftX.GetFName(), User, Device, FCString::Atof(*Part[2]));
			App.OnControllerAnalog(EKeys::Gamepad_LeftY.GetFName(), User, Device, Part.IsValidIndex(3) ? FCString::Atof(*Part[3]) : 0.f);
		}
	}
	else if (Part[0] == TEXT("llegada") && Sim) // a 8 m de la meta: rodando se ve el festejo de verdad
	{
		const rc::Goal& End = LevelActor->SimWorld.Finish;
		Sim->Spawn(rc::Respawn{End.X, End.Y, End.Z + 8, 0});
	}
	else if (Part[0] == TEXT("meta") && Sim)
	{
		Sim->Time = 71.5;
		Finish();
	}
	else if (Part[0] == TEXT("gana") && Duel) Duel->TestWin(FCString::Atoi(*Arg) - 1);
	else if (Part[0] == TEXT("estado"))
	{
		static const TCHAR* const Names[] = {TEXT("menu"), TEXT("juego"), TEXT("pausa"), TEXT("final")};
		FString Text = FString::Printf(TEXT("%s: modo=%s nivel=%s"), *Arg, Names[static_cast<int32>(Mode)], RCNames::LevelId(Save->LevelIndex));
		if (Duel)
		{
			for (int32 Player = 0; Player < Duel->Count(); ++Player)
			{
				const rc::Sim& S = *Duel->Rules()->Sims[Player];
				Text += FString::Printf(TEXT(" | J%d %s %s puntos=%d x=%.2f z=%.2f"), Player + 1, RCNames::MouseId(DuelMice.IsValidIndex(Player) ? DuelMice[Player] : Player), Duel->IsBot(Player) ? TEXT("maquina") : TEXT("persona"), Duel->Points(Player), S.X, S.Z);
			}
		}
		else if (Sim) Text += FString::Printf(TEXT(" t=%.2f z=%.2f"), Sim->Time, Sim->Z);
		if (const URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Text += TEXT(" | ") + Audio->MusicReport();
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] %s"), *Text);
		TellTest(CaptureDir, Text);
	}
}

// Pulsa por el mismo camino que el sistema: dos jugadores en el teclado, dos mandos simulados, pausa con Start y vuelta al menú
void ARCGameMode::DuelKeys(double RealDt)
{
	FSlateApplication& App = FSlateApplication::Get();
	const auto Press = [&App](const FKey& Key, bool bDown, bool bRepeat = false)
	{
		const FKeyEvent Event(Key, FModifierKeysState(), 0, bRepeat, 0, 0);
		if (bDown) App.ProcessKeyDownEvent(Event);
		else App.ProcessKeyUpEvent(Event);
	};
	if (DuelStage == 0) // como si el sistema los hubiera conectado
	{
		for (const int32 Id : {1, 2}) IPlatformInputDeviceMapper::Get().Internal_MapInputDeviceToUser(FInputDeviceId::CreateFromInternalId(Id), FPlatformUserId::CreateFromInternalId(Id), EInputDeviceConnectionState::Connected);
	}
	const auto PadAt = [](int32 Id) { return FInputDeviceId::CreateFromInternalId(Id); };
	const auto User = [](int32 Id) { return FPlatformUserId::CreateFromInternalId(Id); };
	const auto Mark = [this]() { for (int32 Player = 0; Player < Duel->Count(); ++Player) { const rc::Sim& S = *Duel->Rules()->Sims[Player]; DuelFrom[Player].X = S.X; DuelFrom[Player].Z = S.Z; } };
	const auto Tell = [this](const TCHAR* What)
	{
		FString Text;
		for (int32 Player = 0; Player < Duel->Count(); ++Player)
		{
			const rc::Sim& S = *Duel->Rules()->Sims[Player];
			Text += FString::Printf(TEXT(" J%d%s dx=%+.2f dz=%+.2f carga=%.2f |"), Player + 1, Duel->IsBot(Player) ? TEXT("(simulado)") : TEXT(""), S.X - DuelFrom[Player].X, S.Z - DuelFrom[Player].Z, S.Charge);
		}
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] entradas %s: modo=%d%s"), What, static_cast<int32>(Mode), *Text);
	};
	const double T = DuelTime;
	switch (DuelStage)
	{
	case 0:
		if (T < 0.3) return;
		Mark();
		Press(EKeys::Enter, true, true); // repetición de la tecla del menú: no debe contar
		Tell(TEXT("sin tocar"));
		Press(EKeys::W, true);
		Press(EKeys::Up, true);
		if (Duel->Count() > 2)
		{
			App.OnControllerAnalog(EKeys::Gamepad_LeftY.GetFName(), User(1), PadAt(1), 1.f);
			App.OnControllerAnalog(EKeys::Gamepad_LeftY.GetFName(), User(2), PadAt(2), 1.f);
		}
		break;
	case 1:
		if (T < 1.2) return;
		Tell(TEXT("todos hacia arriba"));
		Press(EKeys::W, false);
		Press(EKeys::Up, false);
		Press(EKeys::SpaceBar, true);
		Press(EKeys::Enter, true);
		App.OnControllerAnalog(EKeys::Gamepad_LeftY.GetFName(), User(1), PadAt(1), 0.f);
		App.OnControllerAnalog(EKeys::Gamepad_LeftY.GetFName(), User(2), PadAt(2), 0.f);
		App.OnControllerButtonPressed(EKeys::Gamepad_FaceButton_Bottom.GetFName(), User(1), PadAt(1), false);
		App.OnControllerButtonPressed(EKeys::Gamepad_FaceButton_Bottom.GetFName(), User(2), PadAt(2), false);
		break;
	case 2:
		if (T < 1.7) return;
		Tell(TEXT("todos cargando el salto"));
		Press(EKeys::SpaceBar, false);
		Press(EKeys::Enter, false);
		App.OnControllerButtonReleased(EKeys::Gamepad_FaceButton_Bottom.GetFName(), User(1), PadAt(1), false);
		App.OnControllerButtonReleased(EKeys::Gamepad_FaceButton_Bottom.GetFName(), User(2), PadAt(2), false);
		App.OnControllerButtonPressed(EKeys::Gamepad_Special_Right.GetFName(), User(2), PadAt(2), false);
		Mark();
		Tell(TEXT("Start del segundo mando"));
		break;
	case 3:
		if (T < 2.6) return;
		Tell(TEXT("en pausa, nadie se mueve"));
		App.OnControllerButtonPressed(EKeys::Gamepad_Special_Right.GetFName(), User(1), PadAt(1), false);
		Tell(TEXT("Start otra vez"));
		Press(EKeys::Escape, true);
		Press(EKeys::Escape, false);
		break;
	case 4:
		if (T < 3.2) return;
		Tell(TEXT("Escape pausa"));
		Press(EKeys::Enter, true); // botón Seguir, que tiene el foco
		Press(EKeys::Enter, false);
		Tell(TEXT("Enter en Seguir"));
		StartRun();
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] entradas revancha: puntos=%d ronda=%d"), Duel->Points(0), Duel->Rules()->Round);
		break;
	default:
		if (T < 4) return;
		ToMenu();
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] entradas menu: modo=%d un jugador=%d giro=%.1f empuje=%.1f"), static_cast<int32>(Mode), Sim && !Duel ? 1 : 0, LevelActor->SimWorld.TurnScale, LevelActor->SimWorld.AirPush);
		DuelPlayers = 0;
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	++DuelStage;
}

void ARCGameMode::RaceTest(double RealDt)
{
	if (RaceSettle < 3)
	{
#if WITH_EDITOR
		if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { RaceSettle = 0; return; }
#endif
		RaceSettle += RealDt;
		return;
	}
	if (!Race)
	{
		FString Place = TEXT("paris");
		FParse::Value(FCommandLine::Get(), TEXT("RCCarreraLugar="), Place);
		int32 Where = 0;
		while (Where < RCNames::LevelCount - 1 && Place != RCNames::LevelId(Where)) ++Where;
		std::vector<rcui::Seat> Line(static_cast<size_t>(RacePlayers)); // todos libres: corre la máquina
		for (int32 Player = 0; Player < RacePlayers; ++Player) Line[Player].Mouse = Player;
		CaptureFrames.Reset();
		StartRace(Line, Where);
		if (!Race) RacePlayers = 0;
		return;
	}
	const rc::Race* Rules = Race->Rules();
	if (Rules->T > 0 && !Rules->bDone) CaptureFrames.Add(RealDt);
	if (RaceShots.Num() > 0 && Rules->T >= RaceShots[0])
	{
		FScreenshotRequest::RequestScreenshot(CaptureDir / FString::Printf(TEXT("carrera%d_%.0f.png"), Race->Count(), RaceShots[0]), true, false);
		RaceShots.RemoveAt(0);
	}
	if (Mode != ERCMode::End) return;
	const bool bShoot = RaceAfter < 0.8 && RaceAfter + RealDt >= 0.8;
	RaceAfter += RealDt;
	if (bShoot) FScreenshotRequest::RequestScreenshot(CaptureDir / FString::Printf(TEXT("carrera%d_final.png"), Race->Count()), true, false);
	if (RaceAfter < 1.5) return;
	RaceAfter = 0;
	FString Times;
	int32 Falls = 0;
	for (int32 Player = 0; Player < Race->Count(); ++Player)
	{
		Times += FString::Printf(TEXT("%s%.2f"), Player ? TEXT("/") : TEXT(""), Rules->Finish[Player]);
		Falls += Rules->Sims[Player]->Falls;
	}
	double Total = 0;
	for (double One : CaptureFrames) Total += One;
	CaptureFrames.Sort();
	const int32 Frames = CaptureFrames.Num();
	const FString Result = FString::Printf(TEXT("carrera %d vistas=%d llegadas=%s caidas=%d fps=%.1f fps1%%=%.1f fpsmin=%.1f | %s"), ++RacePlayed, Race->Count(), *Times, Falls,
		Total > 0 ? Frames / Total : 0.0, Frames > 0 ? 1.0 / CaptureFrames[FMath::Min(Frames - 1, Frames * 99 / 100)] : 0.0, Frames > 0 ? 1.0 / CaptureFrames.Last() : 0.0, *Race->WatchReport());
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] %s"), *Result);
	// Shipping no escribe registro: el resultado queda también en un archivo
	FFileHelper::SaveStringToFile(Result + LINE_TERMINATOR, *(CaptureDir / TEXT("carreras.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	CaptureFrames.Reset();
	if (RacePlayed < RaceGames) { Rematch(); return; }
	RacePlayers = 0;
	ToMenu(); // comprueba de paso que las vistas se cierran
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

// Antes de los pasos de cada cuadro: empieza, fotografía y cierra los guiones
void ARCGameMode::ScriptFrame(double RealDt)
{
	if (ScriptSettle < 3)
	{
#if WITH_EDITOR
		if (GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { ScriptSettle = 0; return; }
#endif
		ScriptSettle += RealDt;
		return;
	}
	if (!Script)
	{
		if (++ScriptIndex < ScriptFiles.Num()) { ScriptStart(); return; }
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guion] fin"));
		ScriptFiles.Reset();
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	++ScriptFrameIndex;
	const FString Name = FPaths::GetBaseFilename(ScriptFiles[ScriptIndex]);
	if (!Script->Finished(*Sim))
	{
		if (Script->Clock > 1) CaptureFrames.Add(RealDt);
		if (Script->Clock > 1) TellHitch(ScriptOut, FString::Printf(TEXT("%s t=%.2f z=%.1f"), *Name, Script->Clock, Sim->Z), RealDt);
		if (!Script->Photos.empty() && Script->Clock >= Script->Photos.front().At)
		{
			static const bool bNoUi = FParse::Param(FCommandLine::Get(), TEXT("RCNoUi")); // capturas limpias para la tienda
			FScreenshotRequest::RequestScreenshot(CaptureDir / Name + TEXT("_") + UTF8_TO_TCHAR(Script->Photos.front().Name.c_str()) + TEXT(".png"), !bNoUi, false);
			Script->Photos.erase(Script->Photos.begin());
		}
		return;
	}
	// tras la meta deja ver el confeti y la pantalla final antes de cerrar
	ScriptAfter += RealDt;
	if (Sim->bDone && !bScriptPhoto && ScriptAfter > 3.5)
	{
		bScriptPhoto = true;
		FScreenshotRequest::RequestScreenshot(CaptureDir / Name + TEXT("_final.png"), true, false);
	}
	if (ScriptAfter > (Sim->bDone ? 4.0 : 0.0)) ScriptEnd();
}

// Pasos: 0 menú, 1 salida, 2 frente del ratón, 3 rodar, luego un paso por punto de control y salir
void ARCGameMode::CaptureTick(double RealDt)
{
#if WITH_EDITOR
	if (CaptureTime < 3 && GShaderCompilingManager && GShaderCompilingManager->IsCompiling()) { CaptureTime = 0; return; }
#endif
	const int32 Checks = static_cast<int32>(LevelActor->SimWorld.Checks.size());
	CaptureTime += RealDt;
	const double Length = CaptureStep < 2 ? 8 : 4;
	if (CaptureTime > 2 && !bCaptureShot) CaptureFrames.Add(RealDt);

	CaptureInput = rc::Input();
	CaptureInput.bGo = CaptureStep == 3 && CaptureTime > 2.5;
	CaptureInput.bJump = CaptureStep > 3 && CaptureTime > Length - 0.5; // para ver el anillo de carga
	Pawn->Follow.Drag = CaptureStep == 2 ? 2.4 : 0.0;

	if (!bCaptureShot && CaptureTime >= Length)
	{
		bCaptureShot = true;
		CaptureShot(CaptureStep == 0 ? FString(TEXT("0_menu")) : CaptureStep == 1 ? FString(TEXT("1_salida")) : CaptureStep == 2 ? FString(TEXT("2_frente"))
			: CaptureStep == 3 ? FString(TEXT("3_rodar")) : FString::Printf(TEXT("4_control%d"), CaptureStep - 4));
	}
	if (CaptureTime < Length + 1) return;

	++CaptureStep;
	CaptureTime = 0;
	bCaptureShot = false;
	CaptureFrames.Reset();
	int32 Steps = 4 + Checks;
	FParse::Value(FCommandLine::Get(), TEXT("RCCaptureSteps="), Steps);
	if (CaptureStep >= FMath::Min(Steps, 4 + Checks))
	{
		UE_LOG(LogCheesyDoesIt, Display, TEXT("[Captura] fin"));
		CaptureStep = -1;
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	if (CaptureStep == 1) StartRun();
	if (CaptureStep >= 4)
	{
		Sim->Spawn(LevelActor->SimWorld.Checks[static_cast<size_t>(CaptureStep - 4)]);
		FadeTarget = 0.f;
		MouseHome();
		Pawn->Follow.Reset(Sim->Yaw);
	}
}
#endif

void ARCGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady && !Prepare()) return;
	if ((!Sim && !Duel && !Race) || !IsValid(Pawn)) return;

#if RC_PRUEBAS
	if (CaptureStep >= 0) CaptureTick(DeltaSeconds);
	if (ScriptFiles.Num() > 0) ScriptFrame(DeltaSeconds);
	PauseTest(DeltaSeconds);
	if (SweepLines.Num() > 0) LightSweep(DeltaSeconds);
	if (DuelPlayers > 0) DuelTest(DeltaSeconds);
	if (RacePlayers > 0) RaceTest(DeltaSeconds);
	if (UiLines.Num() > 0) UiTest(DeltaSeconds);
#endif
	if (MenuScene) MenuScene->SetActorHiddenInGame(!MenuStage()); // sus casas ocupan el sitio del recorrido
	if (Duel)
	{
		DuelTick(DeltaSeconds);
		return;
	}
	if (Race)
	{
		RaceTick(DeltaSeconds);
		return;
	}
	double Dt = FMath::Min(static_cast<double>(DeltaSeconds), 0.05);
	Clock += Dt;
	if (Mode == ERCMode::Play || Mode == ERCMode::End)
	{
		rc::Input In = Mode == ERCMode::Play && !Sim->bDone ? Pawn->ReadInput() : rc::Input();
#if RC_PRUEBAS
		if (CaptureStep >= 0) In = CaptureInput;
		const double Speed120 = Script ? ScriptSpeed : 1.0;
#else
		constexpr double Speed120 = 1.0;
#endif
		Accumulator += Dt * Speed120;
		while (Accumulator >= rc::FixedDt)
		{
#if RC_PRUEBAS
			if (Script && ScriptAfter == 0)
			{
				if (Script->Finished(*Sim)) break;
				In = Script->Next(*Sim, rc::FixedDt);
				const size_t First = Sim->Events.size();
				Sim->Step(rc::FixedDt, In);
				SplitStep();
				Watches[0].Step(*Sim, First);
				ScriptRows += rc::Script::Row(*Sim, static_cast<long>(ScriptFrameIndex), static_cast<long>(ScriptStep++), First, In);
				Accumulator -= rc::FixedDt;
				continue;
			}
#endif
			Sim->Step(rc::FixedDt, In);
			Accumulator -= rc::FixedDt;
		}
		UpdateLost(Dt);
		HandleEvents();
		MouseSounds(Dt);
		const double Speed = FMath::Abs(Sim->V);
		if (Sim->bGround && Speed > 3 && Sim->State == rc::EState::Play && FMath::FRand() < Dt * Speed * 2.2)
		{
			FRCBurstParams Dust;
			Dust.Speed = 0.5;
			Dust.Up = 0.7;
			Dust.Size = 0.05;
			Burst->Emit(1, Sim->X, Sim->Y + 0.04, Sim->Z, Dust);
		}
	}
	else if (Mode == ERCMode::Menu)
	{
		Sim->T += Dt;
		Sim->MoveWorld(Dt);
		Sim->Phi = FMath::Sin(Clock * 1.3) * 0.05;
		Sim->Yaw = -0.12 + FMath::Sin(Clock * 0.5) * 0.1;
		// INTERFAZ: al empezar a jugar, NewRun vuelve a poner al ratón en la salida
		if (MenuStage())
		{
			const rc::Vec3& Spot = MenuScene->Spot();
			Sim->X = Spot.X;
			Sim->Y = Spot.Y;
			Sim->Z = Spot.Z;
			Sim->Yaw += MenuScene->Turn();
		}
		Pawn->Follow.MenuTurn = MenuStage() ? MenuScene->Turn() : 0.0;
		Pawn->Follow.MenuSway = MenuStage() ? MenuScene->Sway() : 0.28;
	}
	else Dt = 0;

	if (ConfettiTime > 0 && Dt > 0)
	{
		ConfettiTime -= Dt;
		if (FMath::FRand() < 0.6f)
		{
			const rc::Goal& Goal = LevelActor->SimWorld.Finish;
			FRCBurstParams Paper;
			Paper.Color = 2 + FMath::RandRange(0, 4);
			Paper.Speed = 1.6;
			Paper.Up = 2;
			Paper.Gravity = 4;
			Paper.Life = 1.8;
			Burst->Emit(3, Goal.X + FMath::FRandRange(-1.5, 1.5), Goal.Y + 3.4, Goal.Z, Paper);
		}
	}

	Pawn->UpdateRig(*Sim, Dt, Clock);
	if (Pawn->Rig.Frame.bMouseHit)
	{
		const rc::Vec3& At = Pawn->Rig.Frame.MousePos;
		Burst->Emit(5, At.X, At.Y + 0.05, At.Z, FRCBurstParams());
		Notify(ERCSound::Thud, 0.5, RCConv::Position(At));
	}
	Burst->Update(Dt);
	LevelActor->UpdateVisuals(Clock);
	if (MenuStage()) MenuScene->Update(Sim->T);
	Pawn->UpdateCamera(*Sim, Mode == ERCMode::Menu, Dt, Clock, ConfettiTime, Interface.IsValid() ? Interface->MenuFraction() : 0.0);
	Vals->Follow(*Sim, Dt); // [taller]
	Vals->Update(Sim->T, Pawn->EyeLocation(), Mode == ERCMode::Play); // [vals] con el reloj de la física, no con Clock
#if RC_PRUEBAS
	if (Script) SplitFrame(Dt);
#endif

	MessageTime = FMath::Max(0.0, MessageTime - Dt);
	Fade = FMath::FInterpConstantTo(Fade, FadeTarget, static_cast<float>(Dt), 3.6f);
	UpdateAudio(DeltaSeconds);
	if (FinishIn > 0 && Mode == ERCMode::Play)
	{
		FinishIn -= Dt;
		if (FinishIn <= 0) Finish();
	}
}

FString ARCGameMode::Lesson() const { return Sim && !Sim->bDone && Vals ? Vals->LessonAt(-Sim->Z) : FString(); }
bool ARCGameMode::HasLessons() const { return Vals && Vals->HasLessons(); }

bool ARCGameMode::ChargeRing(FVector2D& OutFraction, float& OutCharge) const
{
	if (Mode != ERCMode::Play || !Sim || !Sim->bCharging || !Pawn) return false;
	const APlayerController* PC = Cast<APlayerController>(Pawn->GetController());
	if (!PC) return false;
	const double Yaw = Pawn->Follow.Yaw;
	FVector2D Screen;
	int32 Width = 0, Height = 0;
	PC->GetViewportSize(Width, Height);
	if (Width <= 0 || Height <= 0 || !PC->ProjectWorldLocationToScreen(RCConv::Position(Sim->X + FMath::Cos(Yaw) * 0.95, Sim->Y + 1.5, Sim->Z + FMath::Sin(Yaw) * 0.95), Screen)) return false;
	OutFraction = FVector2D(Screen.X / Width, Screen.Y / Height);
	OutCharge = static_cast<float>(Sim->Charge);
	return true;
}
