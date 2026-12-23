#include "RCGame/RCGameMode.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCBurst.h"
#include "RCGame/RCEnvironment.h"
#include "RCGame/RCLevelActor.h"
#include "RCGame/RCPawn.h"
#include "RCGame/RCSaveGame.h"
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
		static const TCHAR* const Ids[] = {TEXT("nubes"), TEXT("cocina"), TEXT("paris")};
		return Ids[FMath::Clamp(Index, 0, LevelCount - 1)];
	}

	const TCHAR* WheelId(int32 Index)
	{
		static const TCHAR* const Ids[] = {TEXT("queso"), TEXT("chapa"), TEXT("ficha"), TEXT("dona")};
		return Ids[FMath::Clamp(Index, 0, WheelCount - 1)];
	}

	const TCHAR* MouseId(int32 Index)
	{
		static const TCHAR* const Ids[] = {TEXT("blanco"), TEXT("canela"), TEXT("gris")};
		return Ids[FMath::Clamp(Index, 0, MouseCount - 1)];
	}

	FText LevelName(int32 Index)
	{
		if (Index == 2) return NSLOCTEXT("CheesyDoesIt", "LevelParis", "París sobre los tejados");
		return Index == 1 ? NSLOCTEXT("CheesyDoesIt", "LevelKitchen", "La cocina") : NSLOCTEXT("CheesyDoesIt", "LevelClouds", "Sobre las nubes");
	}

	FText LevelHint(int32 Index)
	{
		if (Index == 2) return NSLOCTEXT("CheesyDoesIt", "LevelParisHint", "Dos cestas, un globo y un gato");
		return Index == 1 ? NSLOCTEXT("CheesyDoesIt", "LevelKitchenHint", "Libros, ollas y una torta") : NSLOCTEXT("CheesyDoesIt", "LevelCloudsHint", "Tablones, saltos y péndulos");
	}

	FText WheelName(int32 Index)
	{
		switch (Index)
		{
		case 1: return NSLOCTEXT("CheesyDoesIt", "WheelCap", "Chapa");
		case 2: return NSLOCTEXT("CheesyDoesIt", "WheelChip", "Ficha");
		case 3: return NSLOCTEXT("CheesyDoesIt", "WheelDonut", "Dona");
		default: return NSLOCTEXT("CheesyDoesIt", "WheelCheese", "Queso");
		}
	}

	FText WheelHint(int32 Index)
	{
		switch (Index)
		{
		case 1: return NSLOCTEXT("CheesyDoesIt", "WheelCapHint", "Rápida y nerviosa");
		case 2: return NSLOCTEXT("CheesyDoesIt", "WheelChipHint", "Salta más alto");
		case 3: return NSLOCTEXT("CheesyDoesIt", "WheelDonutHint", "Lenta y estable");
		default: return NSLOCTEXT("CheesyDoesIt", "WheelCheeseHint", "Equilibrada");
		}
	}

	FText MouseName(int32 Index)
	{
		switch (Index)
		{
		case 1: return NSLOCTEXT("CheesyDoesIt", "MouseCinnamon", "Canela");
		case 2: return NSLOCTEXT("CheesyDoesIt", "MouseSmoke", "Humo");
		default: return NSLOCTEXT("CheesyDoesIt", "MouseCrumb", "Miga");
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
	static ConstructorHelpers::FObjectFinder<UObject> Material(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CookReferences = {Cube.Object, Sphere.Object, Cylinder.Object, Material.Object};
}

bool ARCGameMode::Prepare()
{
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	Pawn = PC ? Cast<ARCPawn>(PC->GetPawn()) : nullptr;
	if (!Pawn || !World->GetGameViewport()) return false;

	Save = Cast<URCSaveGame>(UGameplayStatics::LoadGameFromSlot(SaveSlot(), 0));
	if (!Save) Save = Cast<URCSaveGame>(UGameplayStatics::CreateSaveGameObject(URCSaveGame::StaticClass()));
	Save->LevelIndex = FMath::Clamp(Save->LevelIndex, 0, RCNames::LevelCount - 1);
	Save->WheelIndex = FMath::Clamp(Save->WheelIndex, 0, RCNames::WheelCount - 1);
	Save->MouseIndex = FMath::Clamp(Save->MouseIndex, 0, RCNames::MouseCount - 1);

#if !UE_BUILD_SHIPPING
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
	}
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guardado] volumenes %.1f/%.1f/%.1f"), Save->MasterVolume, Save->MusicVolume, Save->SfxVolume);
#endif

	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	LevelActor = World->SpawnActor<ARCLevelActor>(ARCLevelActor::StaticClass(), FTransform::Identity, Spawn);
	Environment = World->SpawnActor<ARCEnvironment>(ARCEnvironment::StaticClass(), FTransform::Identity, Spawn);
	Burst = World->SpawnActor<ARCBurst>(ARCBurst::StaticClass(), FTransform::Identity, Spawn);
	if (!LevelActor || !Environment || !Burst)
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
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("RCVolStep")))
	{
		ChangeVolume(0, -1);
		ChangeVolume(1, -3);
		ChangeVolume(2, -2);
	}
#endif
	LoadLevel();
	BuildRig();
	NewRun();

	SAssignNew(Interface, SRCRoot).Game(this);
	World->GetGameViewport()->AddViewportWidgetContent(Interface.ToSharedRef(), 10);
	AppActiveHandle = FSlateApplication::Get().OnApplicationActivationStateChanged().AddUObject(this, &ARCGameMode::OnAppActive);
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
#if !UE_BUILD_SHIPPING
	if (bUnattended) return;
#endif
	if (!bActive) PauseRun();
}

// ---------- partida ----------
void ARCGameMode::LoadLevel()
{
	Sim.Reset(); // apunta al mundo del nivel que se va a borrar
	LevelActor->Load(RCNames::LevelId(Save->LevelIndex));
	Environment->Apply(Save->LevelIndex == 2 ? ERCAmbience::Paris : Save->LevelIndex == 1 ? ERCAmbience::Kitchen : ERCAmbience::Clouds);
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

void ARCGameMode::StartRun()
{
	Restart();
	SetMode(ERCMode::Play);
}

void ARCGameMode::Restart()
{
	NewRun();
	Say(NSLOCTEXT("CheesyDoesIt", "Go", "¡A rodar!"), 1.3);
}

void ARCGameMode::Retry()
{
	if (Mode != ERCMode::Play || !Sim || Sim->bDone) return;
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

void ARCGameMode::ButtonSound()
{
	if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->Play(ERCSound::Button);
}

FString ARCGameMode::SaveSlot() const
{
	FString Slot = TEXT("CheesyDoesIt");
#if !UE_BUILD_SHIPPING
	FParse::Value(FCommandLine::Get(), TEXT("RCSaveSlot="), Slot); // para probar el guardado sin tocar la partida real
#endif
	return Slot;
}

void ARCGameMode::SaveNow()
{
#if !UE_BUILD_SHIPPING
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
	if (bRecord)
	{
		Save->BestTimes.Add(BestKey(Save->LevelIndex), Sim->Time);
		SaveNow();
	}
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
			Pawn->Follow.Shake = FMath::Min(0.12, Event.Value * 0.01);
			Notify(ERCSound::Land, Event.Value, Here);
			break;
		}
		case rc::EEvent::Bump:
			Burst->Emit(6, S.X, S.Y + 0.5, S.Z, FRCBurstParams());
			Pawn->Follow.Shake = 0.08;
			Notify(ERCSound::Bump, Event.Value, Here);
			break;
		case rc::EEvent::Fall:
		{
			Pawn->Rig.BeginFly(S);
			const int32 Which = S.Falls % 3;
			Say(Which == 0 ? NSLOCTEXT("CheesyDoesIt", "Ouch1", "¡Ay!") : Which == 1 ? NSLOCTEXT("CheesyDoesIt", "Ouch2", "¡Uy!") : NSLOCTEXT("CheesyDoesIt", "Ouch3", "¡Al suelo!"), 0.9);
			Notify(ERCSound::Fall, 1, Here);
			break;
		}
		case rc::EEvent::Thud:
			Notify(ERCSound::Thud, Event.Value, Here);
			break;
		case rc::EEvent::Lost:
			// en París no hay vuelta desde el faldón y el juego lo devuelve solo (UpdateLost); en los demás se avisa
			if (LevelActor->SimWorld.Drop <= 0) Say(NSLOCTEXT("CheesyDoesIt", "Lost", "Pulsa F (o X en el mando) para volver"), 2.6);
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
			if (S.bStarted) Say(NSLOCTEXT("CheesyDoesIt", "Checkpoint", "Punto de control"), 1.1);
			Notify(ERCSound::Check, 1, Here);
			break;
		case rc::EEvent::Goal:
			ConfettiTime = 2.2;
			FinishIn = 2.3;
			Say(NSLOCTEXT("CheesyDoesIt", "GoalReached", "¡Meta!"), 1.8);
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
		Say(NSLOCTEXT("CheesyDoesIt", "RoofDown", "¡Tejado abajo!"), 0.9);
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
	Audio->Update(Frame, static_cast<float>(RealDt));
}

#if !UE_BUILD_SHIPPING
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
	Save->LevelIndex = Script->Level == "paris" ? 2 : Script->Level == "cocina" ? 1 : 0;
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
	UE_LOG(LogCheesyDoesIt, Display, TEXT("[Guion] %s t=%.2f meta=%d caidas=%d quesitos=%d fps=%.1f fps1%%=%.1f fpsmin=%.1f cuadros=%d guardado=%d"), *Name, ScriptStep * rc::FixedDt, Sim->bDone ? 1 : 0, Sim->Falls,
		BitsTaken(), Total > 0 ? Count / Total : 0.0, Count > 0 ? 1.0 / CaptureFrames[FMath::Min(Count - 1, Count * 99 / 100)] : 0.0, Count > 0 ? 1.0 / CaptureFrames.Last() : 0.0, Count, bSaved ? 1 : 0);
	Script.Reset();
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
	if (!Sim || !IsValid(Pawn)) return;

#if !UE_BUILD_SHIPPING
	if (CaptureStep >= 0) CaptureTick(DeltaSeconds);
	if (ScriptFiles.Num() > 0) ScriptFrame(DeltaSeconds);
	PauseTest(DeltaSeconds);
	if (SweepLines.Num() > 0) LightSweep(DeltaSeconds);
#endif
	double Dt = FMath::Min(static_cast<double>(DeltaSeconds), 0.05);
	Clock += Dt;
	if (Mode == ERCMode::Play || Mode == ERCMode::End)
	{
		rc::Input In = Mode == ERCMode::Play && !Sim->bDone ? Pawn->ReadInput() : rc::Input();
#if !UE_BUILD_SHIPPING
		if (CaptureStep >= 0) In = CaptureInput;
		const double Speed120 = Script ? ScriptSpeed : 1.0;
#else
		constexpr double Speed120 = 1.0;
#endif
		Accumulator += Dt * Speed120;
		while (Accumulator >= rc::FixedDt)
		{
#if !UE_BUILD_SHIPPING
			if (Script && ScriptAfter == 0)
			{
				if (Script->Finished(*Sim)) break;
				In = Script->Next(*Sim, rc::FixedDt);
				const size_t First = Sim->Events.size();
				Sim->Step(rc::FixedDt, In);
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
	Pawn->UpdateCamera(*Sim, Mode == ERCMode::Menu, Dt, Clock, ConfettiTime, Interface.IsValid() ? Interface->MenuFraction() : 0.0);

	MessageTime = FMath::Max(0.0, MessageTime - Dt);
	Fade = FMath::FInterpConstantTo(Fade, FadeTarget, static_cast<float>(Dt), 3.6f);
	UpdateAudio(DeltaSeconds);
	if (FinishIn > 0 && Mode == ERCMode::Play)
	{
		FinishIn -= Dt;
		if (FinishIn <= 0) Finish();
	}
}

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
