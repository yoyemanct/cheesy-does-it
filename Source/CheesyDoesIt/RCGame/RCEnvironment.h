#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCEnvironment.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class USceneComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class UVolumetricCloudComponent;

// Ajustes de luz con su valor final en el código. Fuera de Shipping se pueden cambiar con -RCLight=clave=valor,clave=valor
// o en marcha con -RCLightSweep (ver ARCGameMode::LightSweep).
namespace RCLight
{
#if UE_BUILD_SHIPPING
	inline float Get(const TCHAR*, float Default) { return Default; }
#else
	float Get(const TCHAR* Key, float Default);
	void Set(const FString& Pairs); // sustituye los cambios anteriores
#endif
}

enum class ERCAmbience : uint8 { Clouds, Kitchen, Paris, Madrid };

// Sol, cielo, nubes, niebla y postproceso, ajustados por nivel.
UCLASS()
class ARCEnvironment : public AActor
{
	GENERATED_BODY()

public:
	ARCEnvironment();
	void Apply(ERCAmbience Ambience);

private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome; // cielo pintado de París; los otros niveles usan la atmósfera

	void ApplyParis();
	void ApplyMadrid();
};
