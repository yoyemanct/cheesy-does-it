#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "RCAudioSubsystem.generated.h"

class FRCAudioRecorder;
class UAudioComponent;
class USoundBase;

UENUM(BlueprintType)
enum class ERCSound : uint8 { Charge, Jump, Land, Bump, Fall, Thud, Void, Bit, Check, Goal, Ready, Mouse, Button, Strum, Tambourine, Fold, Unfold, Key, Bellows };

// Lo que el sonido continuo necesita saber en cada cuadro
struct FRCAudioFrame
{
	float Speed = 0.f;    // m/s; 0 si no rueda o está en el aire
	float MaxSpeed = 1.f; // la de la rueda elegida
	float Charge = 0.f;
	bool bCharging = false;
	bool bPaused = false;
	const TCHAR* Place = nullptr; // lugar donde se juega; nullptr = menú
	double Time = -1;             // reloj de la simulación, que manda sobre la música del lugar; -1 = detenido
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
	// Strength: velocidad del golpe en m/s, carga del salto de 0 a 1, número de jugador en Strum, o cercanía de 0 a 1 en las piezas del vals (Fold a Bellows)
	void Play(ERCSound Sound, float Strength = 1.f);
	// Sonido propio de un lugar, por su nombre. Variants > 0: uno al azar entre _1, _2...
	void PlayNamed(const FString& Name, int32 Variants, float Volume);
	// Sonido continuo del lugar; con volumen 0 calla. Un nombre vacío lo quita
	void SetAmbient(const FString& Name, float Volume, int32 Slot = 0); // Slot: 0 o 1, para dos a la vez
	void HushAmbient(); // callados, sin perder por dónde iban
	void Update(const FRCAudioFrame& Frame, float RealDt);
#if RC_PRUEBAS
	FString MusicReport() const; // qué suena y cuánto se ha separado de la simulación
#endif

private:
	USoundBase* Find(const FString& AssetName);
	// Música propia del lugar si existe; si no, S_Musica
	void SetMusic(const TCHAR* InPlace, double Time);
	void PlayMusicAt(double Time);
	void SyncMusic(double Time);
	UAudioComponent* Spawn(const FString& AssetName, float Volume, bool bAutoDestroy);

	UPROPERTY() TMap<FString, TObjectPtr<USoundBase>> Cache;
	UPROPERTY() TObjectPtr<UAudioComponent> Music;
	FString MusicName, Place;
	double MusicHeard = -1, MusicHeardAt = 0, MusicSoughtAt = 0; // última posición avisada por el motor y cuándo
	double Drift = 0, MaxDrift = 0;                              // segundos de adelanto de la música, suavizados
	int32 MusicSeeks = 0;
	bool bMusicFree = true; // la simulación estuvo detenida: hay que volver a buscar la posición
	UPROPERTY() TObjectPtr<UAudioComponent> Roll;
	UPROPERTY() TObjectPtr<UAudioComponent> Ambient[2];
	FString AmbientName[2];
	TMap<FString, int32> LastNamed;
	UPROPERTY() TObjectPtr<UAudioComponent> Charge;
	FRandomStream Random; // propio, para no alterar el azar de las partículas
	TMap<ERCSound, double> LastPlayed;
	TMap<ERCSound, int32> LastVariant;
	bool bStarted = false, bReadyPlayed = false;
	float Duck = 1.f; // 0,5 en pausa
	float MasterVolume = 1.f, MusicVolume = 1.f, SfxVolume = 1.f;

#if RC_PRUEBAS
	TSharedPtr<FRCAudioRecorder, ESPMode::ThreadSafe> Recorder; // -RCAudioOut=archivo.wav
	bool bRollMax = false;                                      // -RCRollMax: rueda siempre a velocidad máxima
#endif
};
