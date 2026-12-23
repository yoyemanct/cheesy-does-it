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
class UDirectionalLightComponent;
class UPointLightComponent;
class USpotLightComponent;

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
	// Lo que mira al jugador: luz principal y agujas del taller. Se llama antes de Update
	void Follow(const rc::Sim& Runner, double Dt);
	// "noche", "aurora", "alba" o "plaza" si el nivel trae cielo propio; vacío si no
	const FString& SkyName() const { return Sky; }
	// Lección que toca a este avance ("rodar", "saltar"...), o vacío. Solo la cueva las trae
	FString LessonAt(double Forward) const;
	bool HasLessons() const { return Lessons.Num() > 0; }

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

	// ---------- piezas sueltas y taller del relojero ----------
	struct FPiece { UStaticMeshComponent* Part = nullptr; rc::Piece What; };
	void AddPieces(const TSharedPtr<FJsonObject>& Json);
	void PaintWorkshop();
	void DressWorkshop(const TSharedPtr<FJsonObject>& Json);
	void LightWorkshop();
	void UpdateWorkshop(double Time, double Beating);
	template <class T> T* AddLight(const TCHAR* Color, float Intensity);
	TArray<FPiece> Pieces;
	TArray<UStaticMeshComponent*> Dancers;
	UStaticMeshComponent* Hands[2] = {};
	rc::Vec3 HandsAt[2];
	UInstancedStaticMeshComponent* Dust = nullptr;
	USpotLightComponent* Key = nullptr;      // sigue al jugador y da la única sombra
	UPointLightComponent* DialLight = nullptr;
	UDirectionalLightComponent* Moon = nullptr;
	std::vector<rc::Vec3> Route;
	rc::Place Stage;
	double StageA = 0, StageB = 0, StageLap = 20;
	double Progress = 0, Chime = 0, KeyYaw = 0;
	rc::Vec3 KeyAt;
	bool bKeySet = false, bRunnerDone = false;

	// ---------- cueva ----------
	void PaintCave();
	void DressCave(const TSharedPtr<FJsonObject>& Json);
	static void Quiet(UStaticMeshComponent& Part); // su relleno ya va pintado: fuera de Lumen y de la luz de las velas
	struct FLesson { FString Id; double From = 0, To = 0; };
	TArray<FLesson> Lessons;
	std::vector<rc::Candle> Candles;
	UPointLightComponent* CandleGlow = nullptr; // alumbra solo al ratón, con lo que dan las velas de alrededor
	UStaticMeshComponent* Boat = nullptr;
	UStaticMeshComponent* BoatFlame = nullptr;

	// ---------- sonidos propios del lugar ("sonidos" en <nivel>_extra.json) ----------
	struct FCue { FString Name; int32 Variants = 0; float Volume = 0; rc::Vec3 Where; double Cycle = 0, Phase = 0, At = 0; double Least = 0, Most = 0, Next = -1; bool bLoop = false, bEverywhere = false; };
	void ReadCues(const TSharedPtr<FJsonObject>& Json);
	void PlayCues(double Before, double Time, const FVector& Camera);
	TArray<FCue> Cues;

	// ---------- puerto de los cerros ----------
	// borde que avisa: ámbar quieto, azul a punto de irse y blanco recién abierto por el haz del faro
	struct FWarnEdge { int32 Mover = 0; UMaterialInstanceDynamic* Paint = nullptr; bool bAwning = false; int32 Shown = -1; };
	struct FAwning { int32 Mover = 0; rc::Awning What; UStaticMeshComponent* Cloth = nullptr; UStaticMeshComponent* Edge = nullptr; UStaticMeshComponent* Arms[2] = {}; USceneComponent* Glow = nullptr; };
	struct FRider { int32 Mover = 0; rc::Vec3 Base; USceneComponent* Glow = nullptr; };
	struct FCableWheel { UStaticMeshComponent* Part = nullptr; rc::Vec3 At; double Side = 1; };
	struct FBird { rc::Gull What; UStaticMeshComponent* Parts[3] = {}; };
	struct FBoat { UStaticMeshComponent* Part = nullptr; rc::Place Where; };
	void PaintHarbor();
	void DressHarbor(const TSharedPtr<FJsonObject>& Json, const ARCLevelActor& Level);
	void UpdateHarbor(double Time, const FVector& Camera);
	UInstancedStaticMeshComponent* AddHalos(const TSharedPtr<FJsonObject>& Json);
	TArray<FWarnEdge> WarnEdges;
	TArray<FAwning> Awnings;
	TArray<FRider> Riders;
	TArray<FCableWheel> CableWheels;
	TArray<FBird> Birds;
	TArray<FBoat> Boats;
	TArray<rc::Place> Chimneys;
	UInstancedStaticMeshComponent* Smoke = nullptr;
	UInstancedStaticMeshComponent* Flash = nullptr;
	UStaticMeshComponent* Beam = nullptr;
	UStaticMeshComponent* Cat = nullptr;
	UStaticMeshComponent* FarCars[2] = {};
	UMaterialInstanceDynamic* Flag = nullptr;
	rc::Vec3 Lamp, FarFrom, FarAlong;
	rc::Place CatAt;
	double FarYaw = 0;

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
