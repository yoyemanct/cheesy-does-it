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
class UMaterialInterface;
class UStaticMeshComponent;
class UVolumetricCloudComponent;

// Ajustes de luz con su valor final en el código. Fuera de Shipping se pueden cambiar con -RCLight=clave=valor,clave=valor
// o en marcha con -RCLightSweep (ver ARCGameMode::LightSweep).
namespace RCLight
{
#if !RC_PRUEBAS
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
	// Después de Apply. Kind: "noche", "aurora" o "alba"; vacío deja lo que puso Apply
	void ApplySky(const FString& Kind);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
	UPROPERTY() TObjectPtr<USkyAtmosphereComponent> Atmosphere;
	UPROPERTY() TObjectPtr<UVolumetricCloudComponent> Clouds;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UMaterialInterface> CaveFog; // niebla de la cueva: va sobre la imagen ya iluminada
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dome; // cielo pintado de París; los otros niveles usan la atmósfera

	// Unreal solo da luz indirecta (Lumen) con una o dos vistas y en calidad suficiente; sin ella, los cuartos cerrados piden menos relleno
	bool HasLumen() const;
	void MatchLumen();
	double RoomFill = 0, RoomBare = 0; // relleno del cuarto con y sin Lumen; 0 = lugar abierto
	bool bLumen = true;

	void ApplyParis();
	void ApplyMadrid();
	void ApplyCave();
	void LeaveCave();
};
