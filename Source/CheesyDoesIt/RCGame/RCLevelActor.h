#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCRig.h"
#include "RCLevelActor.generated.h"

class UMaterialInterface;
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

	// París en formas simples del motor (RCLevelParis.cpp), mientras no exista SM_Paris_Static
	void BuildParis();
	void DressParisMover(USceneComponent* Joint, const FString& MeshName, const rc::Mover& Mover, const rc::Vec3& Base);
	void UpdateParis();
	UMaterialInterface* Paint(const FLinearColor& Color, float Rough = 0.85f);
	USceneComponent* AddBlock(USceneComponent* Parent, const rc::Vec3& Low, const rc::Vec3& High, const FLinearColor& Color);
	USceneComponent* AddRope(USceneComponent* Parent, const rc::Vec3& From, const rc::Vec3& To, double Width);

	UPROPERTY() TObjectPtr<USceneComponent> Root;

	// Las piezas viven en InstanceComponents del actor, que las mantiene vivas
	TArray<FMoverPart> MoverParts;
	TArray<FSpinnerPart> SpinnerParts;
	TArray<USceneComponent*> BitParts;
	USceneComponent* CupPart = nullptr;
	struct FCablePart { USceneComponent* Part = nullptr; int32 Mover = 0; double Top = 0; rc::Vec3 Foot; };
	TArray<FCablePart> Cables; // cuerda que se acorta al subir la cesta
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInterface>> Paints;
};
