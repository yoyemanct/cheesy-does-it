#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCSim.h"
#include "RCCore/RCVals.h"
#include "RCValsActor.generated.h"

class ARCLevelActor;
class FJsonObject;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;

// Disco que se hunde a compás: sombrilla de París, tecla y botón del acordeón. La física ya lo mueve (rc::EMover::Sink);
// aquí van la luz del borde, que pasa de cálida a azul antes de hundirse, y el pliegue de la sombrilla.
struct FRCSinkDisc
{
	int32 Mover = 0;
	USceneComponent* Part = nullptr;
	UMaterialInstanceDynamic* Edge = nullptr;
	rc::Vec3 Base;
	bool bFold = false;
	int32 Shown = -1;                        // último color puesto: 0 cálido, 1 azul

	void Update(const rc::Mover& M, double Time);
};

// Adornos que siguen el vals: gramófono, notas, bruma, bombillas, halos, acordeones, metrónomos, tela del fuelle y cielo.
// En la Plaza Mayor: guitarra gigante, caballito, bombillas y luz de los arcos encendidos.
// Lee Content/Data/<nivel>_extra.json. Si el nivel no tiene ese archivo no crea nada.
UCLASS()
class ARCVals : public AActor
{
	GENERATED_BODY()

public:
	ARCVals();
	void Load(const FString& LevelId, ARCLevelActor& Level);
	// Time es Sim->T: con otro reloj la luz de aviso y el vals se separan de los choques
	void Update(double Time, const FVector& Camera, bool bSounds);
	// "noche", "aurora", "alba" o "plaza" si el nivel trae cielo propio; vacío si no
	const FString& SkyName() const { return Sky; }

private:
	struct FCloth { UStaticMeshComponent* Part = nullptr; int32 Back = 0, Front = 0; double X = 0, Y = 0; };
	struct FGiant { rc::Place Where; TArray<UStaticMeshComponent*> Parts; };

	// Sombrillas, teclas, botones y fuelles suenan al moverse: llenos a 4 m de la cámara y nada a 25 m
	void Sounds(double Time, const FVector& Camera);
	void Clear();
	UStaticMeshComponent* AddMesh(const FString& MeshName, UMaterialInterface* Material = nullptr);
	UStaticMeshComponent* AddShape(UStaticMesh* Mesh, UMaterialInterface* Material);
	UInstancedStaticMeshComponent* AddInstances(UStaticMesh* Mesh, UMaterialInterface* Material, int32 Floats);
	UMaterialInstanceDynamic* Light(const FLinearColor& Color, float Strength);
	void LightSlots(UStaticMeshComponent& Part);
	static void Put(USceneComponent* Part, const rc::Pose& Pose);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<ARCLevelActor> LevelActor;
	// luces compartidas por todas las piezas del nivel
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Steady;    // ribete del camino del cielo
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Bulb;      // bombillas y faroles de París
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Bulb2;     // bombillas del borde y notas de París
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Windows;

	// ---------- Plaza Mayor ----------
	struct FStringPart { UStaticMeshComponent* Part = nullptr; UMaterialInstanceDynamic* Paint = nullptr; };
	struct FArchGlow { UStaticMeshComponent* Parts[3] = {}; };
	struct FBeat { UMaterialInstanceDynamic* Paint = nullptr; float Rest = 0, Gain = 0; };
	void PaintPlaza();                       // antes de repartir los materiales a las mallas
	void DressPlaza(const TSharedPtr<FJsonObject>& Json);
	void UpdatePlaza(double Time, double Beating);
	UMaterialInstanceDynamic* Glossy(const TCHAR* Color, const TCHAR* Glow, float Roughness);
	// nombre del material glTF -> el nuestro
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ArchPaints;
	TArray<FStringPart> Strings;
	TArray<FArchGlow> ArchGlows;
	TArray<FBeat> Beats;
	UStaticMeshComponent* Plate = nullptr;
	UStaticMeshComponent* Horse = nullptr;
	rc::Vec3 Guitar, MusicBox;
	double StrumAt = -1;
	int32 StrumSeen = 0;

	// Las piezas viven en InstanceComponents del actor, que las mantiene vivas
	TArray<FRCSinkDisc> Discs;
	TArray<FCloth> Cloths;
	TArray<FGiant> Accordions, Metronomes;
	TArray<UStaticMeshComponent*> Notes;
	TArray<FVector2f> WindowBeat;            // fuerza en reposo y lo que suma el pulso
	UStaticMeshComponent* Record = nullptr;
	UStaticMeshComponent* Horn = nullptr;
	UStaticMeshComponent* Dome = nullptr;
	UStaticMeshComponent* Sea = nullptr;
	rc::Vec3 RecordAt;
	rc::Pose HornAt;
	double Beat = 1, HeardAt = -1; // HeardAt: última hora en que se miró qué piezas suenan
	FString Sky;
};
