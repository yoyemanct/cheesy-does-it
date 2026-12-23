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
	// ningún sonido continuo pasa de .05
	constexpr float MusicLevel = 0.38f, PlaceMusicLevel = 0.61f, RollLevel = 0.05f, ChargeLevel = 0.30f, ChargeCut = 0.03f;
	// las músicas de los lugares: 96 compases a 168 pulsos por minuto
	constexpr double PlaceMusicLength = 96 * 180.0 / 168.0, MusicFade = 0.05, MaxMusicDrift = 0.04;
	constexpr double MusicLead = 0.03; // lo que tarda el motor en empezar a sonar, medido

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
		case ERCSound::Strum: return {TEXT("S_Rasgueo"), 4};
		case ERCSound::Tambourine: return {TEXT("S_Pandereta"), 2};
		case ERCSound::Fold: return {TEXT("S_Sombrilla_Pliega"), 0};
		case ERCSound::Unfold: return {TEXT("S_Sombrilla_Abre"), 0};
		case ERCSound::Key: return {TEXT("S_Boton"), 3};
		case ERCSound::Bellows: return {TEXT("S_Fuelle"), 0};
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
		case ERCSound::Strum: return 0.55f;
		case ERCSound::Tambourine: return 0.22f;
		case ERCSound::Fold:
		case ERCSound::Unfold: return 0.22f * Strength;
		case ERCSound::Key: return 0.18f * Strength;
		case ERCSound::Bellows: return 0.24f * Strength;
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
	for (int32 Index = 0; Index <= static_cast<int32>(ERCSound::Bellows); ++Index)
	{
		const FRCSoundInfo Info = SoundInfo(static_cast<ERCSound>(Index));
		if (Info.Variants == 0) Find(Info.Name);
		for (int32 Variant = 1; Variant <= Info.Variants; ++Variant) Find(FString::Printf(TEXT("%s_%d"), Info.Name, Variant));
	}
	for (const TCHAR* Id : {TEXT("paris"), TEXT("madrid"), TEXT("cielo1"), TEXT("cielo2"), TEXT("cielo3"), TEXT("taller")}) Find(FString(TEXT("S_Musica_")) + Id);
	for (const TCHAR* Id : {TEXT("paris"), TEXT("madrid"), TEXT("cielo"), TEXT("taller")}) Find(FString(TEXT("S_Meta_")) + Id);
#if RC_PRUEBAS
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
	SetMusic(nullptr, 0);
	Roll = Spawn(TEXT("S_Rodar"), 0.f, false);
}

void URCAudioSubsystem::SetMusic(const TCHAR* InPlace, double Time)
{
	Place = InPlace ? InPlace : TEXT(""); if (Place == TEXT("relojero")) Place = TEXT("taller"); // sus sonidos se llaman como el sitio
	FString Name = TEXT("S_Musica_") + Place;
	if (Place.IsEmpty() || !Find(Name)) Name = TEXT("S_Musica");
	if (Name == MusicName) return;
	MusicName = Name;
	PlayMusicAt(Time);
}

// Cambia de música o de posición con un cruce corto, para que no chasquee
void URCAudioSubsystem::PlayMusicAt(double Time)
{
	if (IsValid(Music)) Music->FadeOut(MusicFade, 0.f);
	Music = nullptr;
	USoundBase* Asset = Find(MusicName);
	if (!Asset) return;
	Music = UGameplayStatics::CreateSound2D(GetGameInstance(), Asset, 1.f, 1.f, 0.f, nullptr, false, true);
	if (!Music) return;
	const bool bPlace = MusicName != TEXT("S_Musica");
	Music->SetVolumeMultiplier((bPlace ? PlaceMusicLevel : MusicLevel) * Duck * MasterVolume * MusicVolume);
	MusicHeard = -1;
	Drift = 0;
	MusicSoughtAt = FPlatformTime::Seconds();
	if (bPlace)
	{
		Music->OnAudioPlaybackPercentNative.AddWeakLambda(this, [this](const UAudioComponent* Component, const USoundWave*, const float Percent)
		{
			if (Component != Music) return;
			MusicHeard = FMath::Frac(static_cast<double>(Percent)) * PlaceMusicLength;
			MusicHeardAt = FPlatformTime::Seconds();
		});
	}
	Music->FadeIn(static_cast<float>(MusicFade), 1.f, bPlace ? static_cast<float>(FMath::Fmod(FMath::Max(0.0, Time) + MusicLead, PlaceMusicLength)) : 0.f);
}

// La simulación manda, nunca el audio
void URCAudioSubsystem::SyncMusic(double Time)
{
	if (MusicName == TEXT("S_Musica") || !IsValid(Music)) return;
	if (Time < 0)
	{
		bMusicFree = true;
		return;
	}
	const double Now = FPlatformTime::Seconds();
	if (MusicHeard < 0 || Now - MusicSoughtAt < 0.4) return; // recién puesta, las primeras lecturas aún no valen
	double Ahead = MusicHeard + (Now - MusicHeardAt) - FMath::Fmod(Time, PlaceMusicLength);
	Ahead -= PlaceMusicLength * FMath::RoundToDouble(Ahead / PlaceMusicLength);
	MusicHeard = -1; // cada aviso del motor cuenta una vez
	if (bMusicFree || FMath::Abs(Ahead) > 0.5) // tras una pausa o al empezar de nuevo, enseguida
	{
		bMusicFree = false;
		if (FMath::Abs(Ahead) <= MaxMusicDrift) return;
	}
	else
	{
		// el aviso llega con el paso de los cuadros: se juzga la media, no cada lectura
		Drift += (Ahead - Drift) * 0.05;
		if (Now - MusicSoughtAt < 1) return;
		MaxDrift = FMath::Max(MaxDrift, FMath::Abs(Drift));
		if (FMath::Abs(Drift) <= MaxMusicDrift) return;
	}
	++MusicSeeks;
	PlayMusicAt(Time);
}

#if RC_PRUEBAS
FString URCAudioSubsystem::MusicReport() const
{
	return FString::Printf(TEXT("musica=%s desfase=%.0f ms max=%.0f ms saltos=%d"), *MusicName, Drift * 1000, MaxDrift * 1000, MusicSeeks);
}
#endif

void URCAudioSubsystem::Deinitialize()
{
#if RC_PRUEBAS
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
	const FString GoalName = TEXT("S_Meta_") + (Place.StartsWith(TEXT("cielo")) ? FString(TEXT("cielo")) : Place);
	const bool bPlaceGoal = Sound == ERCSound::Goal && !Place.IsEmpty() && Find(GoalName);
	const bool bLesson = Sound == ERCSound::Check && Place == TEXT("cueva") && Find(TEXT("S_Leccion")); // cada control de la cueva cierra una lección
	const float Volume = (bPlaceGoal ? 0.60f : bLesson ? 0.35f : Level(Sound, Strength)) * MasterVolume * SfxVolume;
	if (Volume <= 0.f) return;
	// un mismo choque puede avisar por varios lados a la vez: suena uno solo
	const double Now = FPlatformTime::Seconds();
	double& Last = LastPlayed.FindOrAdd(Sound, -1.0);
	if (Now - Last < 0.06) return;
	Last = Now;

	const FRCSoundInfo Info = SoundInfo(Sound);
	FString Name = bPlaceGoal ? GoalName : bLesson ? FString(TEXT("S_Leccion")) : FString(Info.Name);
	float Pitch = 1.f;
	if (Sound == ERCSound::Strum) Name += FString::Printf(TEXT("_%d"), FMath::Clamp(FMath::RoundToInt32(Strength), 1, Info.Variants)); // cada jugador tiene el suyo
	else if (Info.Variants > 0)
	{
		// al azar entre las otras: nunca la misma dos veces seguidas
		int32& Variant = LastVariant.FindOrAdd(Sound, 0);
		Variant = Variant == 0 ? Random.RandRange(1, Info.Variants) : (Variant - 1 + Random.RandRange(1, Info.Variants - 1)) % Info.Variants + 1;
		Name += FString::Printf(TEXT("_%d"), Variant);
		Pitch = Random.FRandRange(0.96f, 1.04f);
	}
#if RC_PRUEBAS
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

void URCAudioSubsystem::PlayNamed(const FString& InName, int32 Variants, float InVolume)
{
	const float Volume = InVolume * MasterVolume * SfxVolume;
	if (Volume <= 0.001f) return;
	FString Name = InName;
	float Pitch = 1.f;
	if (Variants > 0)
	{
		int32& Variant = LastNamed.FindOrAdd(InName, 0);
		Variant = Variant == 0 || Variants == 1 ? Random.RandRange(1, Variants) : (Variant - 1 + Random.RandRange(1, Variants - 1)) % Variants + 1;
		Name += FString::Printf(TEXT("_%d"), Variant);
		Pitch = Random.FRandRange(0.96f, 1.04f);
	}
#if RC_PRUEBAS
	if (Recorder) Recorder->Mark(FString::Printf(TEXT("%s %.3f"), *Name, Volume));
#endif
	if (USoundBase* Asset = Find(Name)) UGameplayStatics::PlaySound2D(GetGameInstance(), Asset, Volume, Pitch);
}

void URCAudioSubsystem::HushAmbient()
{
	for (UAudioComponent* Sound : Ambient)
	{
		if (IsValid(Sound)) Sound->SetVolumeMultiplier(0.f);
	}
}

void URCAudioSubsystem::SetAmbient(const FString& Name, float Volume, int32 Slot)
{
	if (Slot < 0 || Slot > 1) return;
	TObjectPtr<UAudioComponent>& Sound = Ambient[Slot];
	if (Name != AmbientName[Slot])
	{
		if (IsValid(Sound)) Sound->FadeOut(0.3f, 0.f);
		Sound = Name.IsEmpty() ? nullptr : Spawn(Name, 0.f, true);
		AmbientName[Slot] = Name;
	}
	if (IsValid(Sound)) Sound->SetVolumeMultiplier(Volume * Duck * MasterVolume * SfxVolume);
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
#if RC_PRUEBAS
			if (Recorder) Recorder->Mark(TEXT("corte_carga"));
#endif
			Charge->SetPaused(false);
			Charge->FadeOut(ChargeCut, 0.f); // al soltar o al caer
			Charge = nullptr;
		}
	}
	SetMusic(Frame.Place, Frame.Time);
	SyncMusic(Frame.Time);
	if (IsValid(Music))
	{
		Duck = FMath::FInterpConstantTo(Duck, Frame.bPaused ? 0.5f : 1.f, RealDt, 2.f);
		Music->SetVolumeMultiplier((MusicName == TEXT("S_Musica") ? MusicLevel : PlaceMusicLevel) * Duck * MasterVolume * MusicVolume);
	}
	if (IsValid(Roll))
	{
		float Speed = Frame.Speed;
#if RC_PRUEBAS
		if (bRollMax) Speed = Frame.MaxSpeed;
#endif
		Roll->SetVolumeMultiplier(RollLevel * FMath::Clamp(Speed / FMath::Max(1.f, Frame.MaxSpeed), 0.f, 1.f) * MasterVolume * SfxVolume);
		Roll->SetPitchMultiplier(0.7f + Speed * 0.07f);
	}
}
