#include "RCGame/RCAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "RCGame/RCAudioRecorder.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float MusicLevel = 0.38f, RollLevel = 0.10f, ChargeLevel = 0.30f, ChargeCut = 0.03f;

	struct FRCSoundInfo { const TCHAR* Name; int32 Variants; };

	FRCSoundInfo SoundInfo(ERCSound Sound)
	{
		switch (Sound)
		{
		case ERCSound::Charge: return {TEXT("S_Carga"), 0};
		case ERCSound::Jump: return {TEXT("S_Salto"), 0};
		case ERCSound::Land: return {TEXT("S_Aterrizaje"), 3};
		case ERCSound::Bump: return {TEXT("S_Golpe"), 3};
		case ERCSound::Fall: return {TEXT("S_Caida"), 3};
		case ERCSound::Thud: return {TEXT("S_Porrazo"), 0};
		case ERCSound::Void: return {TEXT("S_Vacio"), 0};
		case ERCSound::Bit: return {TEXT("S_Quesito"), 0};
		case ERCSound::Check: return {TEXT("S_Control"), 0};
		case ERCSound::Goal: return {TEXT("S_Meta"), 0};
		case ERCSound::Ready: return {TEXT("S_CargaLista"), 0};
		case ERCSound::Mouse: return {TEXT("S_Raton"), 3};
		default: return {TEXT("S_Boton"), 0};
		}
	}

	// Niveles de docs/sonido.md; 0 = no suena
	float Level(ERCSound Sound, float Strength)
	{
		switch (Sound)
		{
		case ERCSound::Charge: return ChargeLevel;
		case ERCSound::Jump: return 0.55f * (0.6f + 0.4f * FMath::Clamp(Strength, 0.f, 1.f));
		case ERCSound::Land: return Strength > 2.f ? FMath::Min(0.75f, 0.09f * Strength) : 0.f;
		case ERCSound::Bump: return Strength > 1.2f ? FMath::Min(0.7f, 0.12f * Strength) : 0.f;
		case ERCSound::Fall: return 0.60f;
		case ERCSound::Thud: return 0.70f;
		case ERCSound::Void: return 0.45f;
		case ERCSound::Bit: return 0.40f;
		case ERCSound::Check: return 0.50f;
		case ERCSound::Goal: return 0.70f;
		case ERCSound::Ready: return 0.35f;
		case ERCSound::Mouse: return 0.45f;
		default: return 0.40f;
		}
	}
}

USoundBase* URCAudioSubsystem::Find(const FString& AssetName)
{
	if (const TObjectPtr<USoundBase>* Known = Cache.Find(AssetName)) return *Known;
	const FString Package = TEXT("/Game/Audio/") + AssetName;
	USoundBase* Sound = FPackageName::DoesPackageExist(Package) ? LoadObject<USoundBase>(nullptr, *(Package + TEXT(".") + AssetName)) : nullptr;
	Cache.Add(AssetName, Sound);
	return Sound;
}

UAudioComponent* URCAudioSubsystem::Spawn(const FString& AssetName, float Volume, bool bAutoDestroy)
{
	USoundBase* Asset = Find(AssetName);
	return Asset ? UGameplayStatics::SpawnSound2D(GetGameInstance(), Asset, Volume, 1.f, 0.f, nullptr, false, bAutoDestroy) : nullptr;
}

void URCAudioSubsystem::Start()
{
	if (bStarted) return;
	bStarted = true;
	Random.GenerateNewSeed();
	for (int32 Index = 0; Index <= static_cast<int32>(ERCSound::Button); ++Index)
	{
		const FRCSoundInfo Info = SoundInfo(static_cast<ERCSound>(Index));
		if (Info.Variants == 0) Find(Info.Name);
		for (int32 Variant = 1; Variant <= Info.Variants; ++Variant) Find(FString::Printf(TEXT("%s_%d"), Info.Name, Variant));
	}
#if !UE_BUILD_SHIPPING
	bRollMax = FParse::Param(FCommandLine::Get(), TEXT("RCRollMax"));
	FString Text;
	TArray<FString> Part;
	// Para medir por separado, sin tocar lo guardado: -RCVol=general/música/efectos
	if (FParse::Value(FCommandLine::Get(), TEXT("RCVol="), Text) && Text.ParseIntoArray(Part, TEXT("/")) == 3)
	{
		SetVolumes(FCString::Atof(*Part[0]), FCString::Atof(*Part[1]), FCString::Atof(*Part[2]));
	}
	if (FParse::Value(FCommandLine::Get(), TEXT("RCAudioOut="), Text)) Recorder = FRCAudioRecorder::Begin(GetGameInstance()->GetWorld(), Text);
#endif
	Music = Spawn(TEXT("S_Musica"), MusicLevel * MasterVolume * MusicVolume, false);
	Roll = Spawn(TEXT("S_Rodar"), 0.f, false);
}

void URCAudioSubsystem::Deinitialize()
{
#if !UE_BUILD_SHIPPING
	if (Recorder) Recorder->End();
	Recorder.Reset();
#endif
	Super::Deinitialize();
}

void URCAudioSubsystem::SetVolumes(float InMaster, float InMusic, float InSfx)
{
	MasterVolume = InMaster;
	MusicVolume = InMusic;
	SfxVolume = InSfx;
}

void URCAudioSubsystem::Play(ERCSound Sound, float Strength)
{
	const float Volume = Level(Sound, Strength) * MasterVolume * SfxVolume;
	if (Volume <= 0.f) return;
	// un mismo choque puede avisar por varios lados a la vez: suena uno solo
	const double Now = FPlatformTime::Seconds();
	double& Last = LastPlayed.FindOrAdd(Sound, -1.0);
	if (Now - Last < 0.06) return;
	Last = Now;

	const FRCSoundInfo Info = SoundInfo(Sound);
	FString Name = Info.Name;
	float Pitch = 1.f;
	if (Info.Variants > 0)
	{
		// al azar entre las otras: nunca la misma dos veces seguidas
		int32& Variant = LastVariant.FindOrAdd(Sound, 0);
		Variant = Variant == 0 ? Random.RandRange(1, Info.Variants) : (Variant - 1 + Random.RandRange(1, Info.Variants - 1)) % Info.Variants + 1;
		Name += FString::Printf(TEXT("_%d"), Variant);
		Pitch = Random.FRandRange(0.96f, 1.04f);
	}
#if !UE_BUILD_SHIPPING
	if (Recorder) Recorder->Mark(FString::Printf(TEXT("%s %.3f"), *Name, Volume));
#endif
	if (Sound == ERCSound::Charge)
	{
		if (IsValid(Charge)) Charge->FadeOut(ChargeCut, 0.f);
		Charge = Spawn(Name, Volume, true);
		bReadyPlayed = false;
	}
	else if (USoundBase* Asset = Find(Name)) UGameplayStatics::PlaySound2D(GetGameInstance(), Asset, Volume, Pitch);
}

void URCAudioSubsystem::Update(const FRCAudioFrame& Frame, float RealDt)
{
	if (Frame.bCharging && Frame.Charge >= 1.f && !bReadyPlayed)
	{
		bReadyPlayed = true;
		Play(ERCSound::Ready);
	}
	if (IsValid(Charge))
	{
		if (Frame.bCharging) Charge->SetPaused(Frame.bPaused);
		else
		{
#if !UE_BUILD_SHIPPING
			if (Recorder) Recorder->Mark(TEXT("corte_carga"));
#endif
			Charge->SetPaused(false);
			Charge->FadeOut(ChargeCut, 0.f); // al soltar o al caer
			Charge = nullptr;
		}
	}
	if (IsValid(Music))
	{
		Duck = FMath::FInterpConstantTo(Duck, Frame.bPaused ? 0.5f : 1.f, RealDt, 2.f);
		Music->SetVolumeMultiplier(MusicLevel * Duck * MasterVolume * MusicVolume);
	}
	if (IsValid(Roll))
	{
		float Speed = Frame.Speed;
#if !UE_BUILD_SHIPPING
		if (bRollMax) Speed = Frame.MaxSpeed;
#endif
		Roll->SetVolumeMultiplier(RollLevel * FMath::Clamp(Speed / FMath::Max(1.f, Frame.MaxSpeed), 0.f, 1.f) * MasterVolume * SfxVolume);
		Roll->SetPitchMultiplier(0.7f + Speed * 0.07f);
	}
}
