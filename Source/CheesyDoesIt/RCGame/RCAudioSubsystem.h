#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RCAudioSubsystem.generated.h"

class FRCAudioRecorder;
class UAudioComponent;
class USoundBase;

UENUM(BlueprintType)
enum class ERCSound : uint8 { Charge, Jump, Land, Bump, Fall, Thud, Void, Bit, Check, Goal, Ready, Mouse, Button };

// Lo que el sonido continuo necesita saber en cada cuadro
struct FRCAudioFrame
{
	float Speed = 0.f;    // m/s; 0 si no rueda o está en el aire
	float MaxSpeed = 1.f; // la de la rueda elegida
	float Charge = 0.f;
	bool bCharging = false;
	bool bPaused = false;
};

// Punto único del sonido. Los assets de /Game/Audio los crea Content/Python/import_audio.py; niveles en docs/sonido.md.
// Lo que falte se queda en silencio.
UCLASS()
class URCAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	// Carga los sonidos y arranca la música y la rueda; las llamadas siguientes no hacen nada
	void Start();
	void SetVolumes(float InMaster, float InMusic, float InSfx);
	// Strength: velocidad del golpe en m/s, o carga del salto de 0 a 1
	void Play(ERCSound Sound, float Strength = 1.f);
	void Update(const FRCAudioFrame& Frame, float RealDt);

private:
	USoundBase* Find(const FString& AssetName);
	UAudioComponent* Spawn(const FString& AssetName, float Volume, bool bAutoDestroy);

	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Cache;
	UPROPERTY() TObjectPtr<UAudioComponent> Music;
	UPROPERTY() TObjectPtr<UAudioComponent> Roll;
	UPROPERTY() TObjectPtr<UAudioComponent> Charge;
	FRandomStream Random; // propio, para no alterar el azar de las partículas
	TMap<ERCSound, double> LastPlayed;
	TMap<ERCSound, int32> LastVariant;
	bool bStarted = false, bReadyPlayed = false;
	float Duck = 1.f; // 0,5 en pausa
	float MasterVolume = 1.f, MusicVolume = 1.f, SfxVolume = 1.f;

#if !UE_BUILD_SHIPPING
	TSharedPtr<FRCAudioRecorder, ESPMode::ThreadSafe> Recorder; // -RCAudioOut=archivo.wav
	bool bRollMax = false;                                      // -RCRollMax: rueda siempre a velocidad máxima
#endif
};
