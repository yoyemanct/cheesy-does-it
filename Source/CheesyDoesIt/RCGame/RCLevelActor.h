#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCRig.h"
#include "RCLevelActor.generated.h"

class USceneComponent;

// Lee Content/Data/<nivel>.json, llena el mundo de la física y pone las mallas.
UCLASS()
class ARCLevelActor : public AActor
{
	GENERATED_BODY()

public:
	ARCLevelActor();

	// Nunca falla del todo: si el JSON no sirve, deja una plataforma simple con meta y lo escribe en el registro.
	void Load(const FString& LevelId);
	void UpdateVisuals(double Time);

	rc::World SimWorld;

private:
	struct FMoverPart { USceneComponent* Part = nullptr; int32 Mover = 0; rc::Vec3 Base; };
	struct FSpinnerPart { USceneComponent* Part = nullptr; double Speed = 0; double Phase = 0; };

	bool ReadJson(const FString& LevelId);
	void Clear();
	void BuildFallbackGeometry();

	UPROPERTY() TObjectPtr<USceneComponent> Root;

	// Las piezas viven en InstanceComponents del actor, que las mantiene vivas
	TArray<FMoverPart> MoverParts;
	TArray<FSpinnerPart> SpinnerParts;
	TArray<USceneComponent*> BitParts;
	USceneComponent* CupPart = nullptr;
};
