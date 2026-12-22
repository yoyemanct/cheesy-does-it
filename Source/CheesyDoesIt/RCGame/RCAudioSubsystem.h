#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RCAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

UENUM(BlueprintType)
enum class ERCSound : uint8 { Charge, Jump, Land, Bump, Fall, Thud, Void, Bit, Check, Goal };

// Punto único del sonido. Para añadir uno basta importar un asset en /Game/Audio con el nombre que da SoundName():
// S_Carga, S_Salto, S_Aterrizaje, S_Golpe, S_Caida, S_Porrazo, S_Vacio, S_Quesito, S_Control, S_Meta.
// En bucle: S_Rodar, S_Musica_nubes, S_Musica_cocina. En esos assets hay que marcar Looping y poner
// Virtualization Mode = Play When Silent, porque arrancan casi en silencio.
// Lo que falte se queda en silencio.
UCLASS()
class URCAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void SetVolumes(float InMaster, float InMusic, float InSfx);
	// Strength: velocidad del golpe en m/s, o carga del salto de 0 a 1
	void Play(ERCSound Sound, float Strength = 1.f);
	void SetMusic(const FString& LevelId);
	// Speed en m/s; 0 si no rueda
	void UpdateRoll(float Speed);

	static FString SoundName(ERCSound Sound);

private:
	USoundBase* Find(const FString& AssetName);
	UAudioComponent* StartLoop(const FString& AssetName, float Volume);

	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Cache;
	UPROPERTY() TObjectPtr<UAudioComponent> Music;
	UPROPERTY() TObjectPtr<UAudioComponent> Roll;
	bool bRollTried = false;
	float MasterVolume = 1.f, MusicVolume = 1.f, SfxVolume = 1.f;
};
