#include "RCGame/RCAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

FString URCAudioSubsystem::SoundName(ERCSound Sound)
{
	switch (Sound)
	{
	case ERCSound::Charge: return TEXT("S_Carga");
	case ERCSound::Jump: return TEXT("S_Salto");
	case ERCSound::Land: return TEXT("S_Aterrizaje");
	case ERCSound::Bump: return TEXT("S_Golpe");
	case ERCSound::Fall: return TEXT("S_Caida");
	case ERCSound::Thud: return TEXT("S_Porrazo");
	case ERCSound::Void: return TEXT("S_Vacio");
	case ERCSound::Bit: return TEXT("S_Quesito");
	case ERCSound::Check: return TEXT("S_Control");
	case ERCSound::Goal: return TEXT("S_Meta");
	}
	return FString();
}

USoundBase* URCAudioSubsystem::Find(const FString& AssetName)
{
	if (const TObjectPtr<USoundBase>* Known = Cache.Find(AssetName)) return *Known;
	const FString Package = TEXT("/Game/Audio/") + AssetName;
	USoundBase* Sound = FPackageName::DoesPackageExist(Package) ? LoadObject<USoundBase>(nullptr, *(Package + TEXT(".") + AssetName)) : nullptr;
	Cache.Add(AssetName, Sound);
	return Sound;
}

void URCAudioSubsystem::SetVolumes(float InMaster, float InMusic, float InSfx)
{
	MasterVolume = InMaster;
	MusicVolume = InMusic;
	SfxVolume = InSfx;
	if (IsValid(Music)) Music->SetVolumeMultiplier(FMath::Max(0.0001f, MasterVolume * MusicVolume));
}

void URCAudioSubsystem::Play(ERCSound Sound, float Strength)
{
	const float Volume = MasterVolume * SfxVolume;
	if (Volume <= 0.f) return;
	USoundBase* Asset = Find(SoundName(Sound));
	if (!Asset) return;
	float Gain = 1.f, Pitch = 1.f;
	if (Sound == ERCSound::Land || Sound == ERCSound::Bump) Gain = FMath::Clamp(Strength * 0.16f, 0.15f, 1.5f);
	if (Sound == ERCSound::Jump) Pitch = 0.9f + 0.3f * Strength;
	UGameplayStatics::PlaySound2D(GetGameInstance(), Asset, Volume * Gain, Pitch);
}

UAudioComponent* URCAudioSubsystem::StartLoop(const FString& AssetName, float Volume)
{
	USoundBase* Asset = Find(AssetName);
	// se crea aunque el volumen sea 0, para poder subirlo después
	return Asset ? UGameplayStatics::SpawnSound2D(GetGameInstance(), Asset, FMath::Max(0.0001f, Volume), 1.f, 0.f, nullptr, false, false) : nullptr;
}

void URCAudioSubsystem::SetMusic(const FString& LevelId)
{
	if (IsValid(Music)) Music->Stop();
	Music = StartLoop(TEXT("S_Musica_") + LevelId, MasterVolume * MusicVolume);
}

void URCAudioSubsystem::UpdateRoll(float Speed)
{
	if (!bRollTried)
	{
		bRollTried = true;
		Roll = StartLoop(TEXT("S_Rodar"), 0.f);
	}
	if (!IsValid(Roll)) return;
	Roll->SetVolumeMultiplier(FMath::Max(0.0001f, FMath::Min(0.9f, Speed * 0.13f) * MasterVolume * SfxVolume));
	Roll->SetPitchMultiplier(0.7f + Speed * 0.07f);
}
