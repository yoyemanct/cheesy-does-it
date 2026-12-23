#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCDuel.h"
#include "RCCore/RCRig.h"
#include "RCLevelActor.generated.h"

class UInstancedStaticMeshComponent;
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
	// Solo en los niveles de partida ("mode": "duel")
	bool bDuel = false;
	std::vector<rc::Respawn> Starts;
	std::vector<rc::Arch> Arches;
	void LightArch(int32 Index, bool bOn, bool bStrum = true); // bStrum: apagarlo hace rasguear la guitarra
	bool IsArchLit(int32 Index) const { return ArchParts.IsValidIndex(Index) && ArchParts[Index].bLit; }
	int32 ArchStrums() const { return Strums; } // [plaza] sube cada vez que se apaga un arco encendido: la guitarra rasguea

	struct FMoverPart { USceneComponent* Part = nullptr; int32 Mover = 0; rc::Vec3 Base; };
	const TArray<FMoverPart>& GetMoverParts() const { return MoverParts; }

private:
	struct FSpinnerPart { USceneComponent* Part = nullptr; double Speed = 0; double Phase = 0; };

	bool ReadJson(const FString& LevelId);
	void Clear();
	void BuildFallbackGeometry();
	void DressDuel(); // arcos apagado y encendido, y su haz

	// Lo que París lleva además de su malla: ciudad, agua, halos, humo, polea y saco (RCLevelParis.cpp)
	void DressParis();
	void UpdateParis(double Time);
	UMaterialInterface* Paint(const FLinearColor& Color, float Rough = 0.85f);

	UPROPERTY() TObjectPtr<USceneComponent> Root;

	// Las piezas viven en InstanceComponents del actor, que las mantiene vivas
	TArray<FMoverPart> MoverParts;
	TArray<FSpinnerPart> SpinnerParts;
	TArray<USceneComponent*> BitParts;
	USceneComponent* CupPart = nullptr;
	rc::Vec3 CupAt;
	double CupSize = 0; // 0: la copa flota sobre la meta
	struct FCablePart { USceneComponent* Part = nullptr; int32 Mover = 0; double Top = 0; rc::Vec3 Foot; };
	TArray<FCablePart> Cables; // cuerda que se acorta al subir la cesta
	USceneComponent* SackPart = nullptr;
	USceneComponent* SackRope = nullptr;
	TArray<USceneComponent*> WheelParts;
	int32 PulleyMover = -1;
	double SackY = 0, SackV = 0, LastTime = 0;
	struct FChimney { rc::Vec3 At; double Size = 1; };
	TArray<FChimney> Chimneys;
	UInstancedStaticMeshComponent* Smoke = nullptr;
	struct FArchPart { USceneComponent* Off = nullptr; USceneComponent* On = nullptr; bool bLit = false; };
	int32 Strums = 0;
	TArray<FArchPart> ArchParts;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInterface>> Paints;
};
