#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RCSaveGame.generated.h"

// Opciones y mejores tiempos. Los niveles, ruedas y ratones van por índice (ver RCNames en RCGameMode.h).
UCLASS()
class URCSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 LevelIndex = 0;
	UPROPERTY() int32 WheelIndex = 0;
	UPROPERTY() int32 MouseIndex = 0;
	UPROPERTY() bool bEasy = true;
	UPROPERTY() float MasterVolume = 1.f;
	UPROPERTY() float MusicVolume = 1.f; // los niveles de docs/sonido.md ya la dejan en su sitio
	UPROPERTY() float SfxVolume = 1.f;
	// "nubes" en modo asistido, "nubes.real" en modo real
	UPROPERTY() TMap<FString, double> BestTimes;
	// INTERFAZ: por nivel, sin separar por modo: más quesitos en una llegada, y cuántos tiene
	UPROPERTY() TMap<FString, int32> BestBits;
	UPROPERTY() TMap<FString, int32> LevelBits;
	UPROPERTY() int32 MeterMode = 0; // medidor de equilibrio: 0 automático, 1 siempre, 2 nunca
	UPROPERTY() bool bShake = true;
	UPROPERTY() bool bTuned = false; // ya se eligió la calidad de imagen según este PC
	UPROPERTY() bool bHints = true;
	UPROPERTY() FString Language; // código de la tabla de textos; vacío = el del sistema
};
