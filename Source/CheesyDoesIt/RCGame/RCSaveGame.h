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
};
