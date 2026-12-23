// Carga de mallas por ruta, con formas básicas del motor cuando falta una, y conversión de ejes.
#pragma once

#include "CoreMinimal.h"
#include "RCCore/RCRig.h"

class AActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class USceneComponent;

enum class ERCBasic : uint8 { Cube, Sphere, Cylinder, Plane };

struct FRCFallback
{
	ERCBasic Shape = ERCBasic::Cube;
	FVector Size = FVector(20.0);          // cm, ejes de Unreal
	FVector Offset = FVector::ZeroVector;  // cm
	FRotator Rotation = FRotator::ZeroRotator;
	FLinearColor Color = FLinearColor(0.8f, 0.5f, 0.1f);
	UMaterialInterface* Material = nullptr; // si es nulo, se tiñe el material básico con Color
	bool bShadow = true;
};

namespace RCAssets
{
	// Crea una articulación (escena) con su malla colgando. Si /Game/Meshes/<MeshName> no existe, usa la forma de reserva.
	USceneComponent* AddPart(AActor* Owner, USceneComponent* Parent, const FString& MeshName, const FRCFallback& Fallback);
	// Solo la forma básica, sin buscar malla ni avisar
	USceneComponent* AddBasic(AActor* Owner, USceneComponent* Parent, const FRCFallback& Shape);
	UMaterialInterface* Tinted(UObject* Outer, const FLinearColor& Color);
	bool MeshExists(const FString& MeshName);
	// Muchas copias de una forma básica en un solo dibujo
	UInstancedStaticMeshComponent* AddInstances(AActor* Owner, USceneComponent* Parent, const FRCFallback& Shape, const TArray<FTransform>& Copies);
}

namespace RCConv
{
	inline FVector Position(const rc::Vec3& Metres)
	{
		const rc::Vec3 E = rc::ToEngine(Metres);
		return FVector(E.X, E.Y, E.Z) * 100.0;
	}
	inline FVector Position(double X, double Y, double Z) { return Position(rc::Vec3{X, Y, Z}); }
	inline FVector Scale(const rc::Vec3& S)
	{
		const rc::Vec3 E = rc::ScaleToEngine(S);
		return FVector(E.X, E.Y, E.Z);
	}
	inline FQuat Rotation(const rc::Vec3& Euler)
	{
		const rc::Quat Q = rc::ToEngine(rc::FromEuler(Euler));
		return FQuat(Q.X, Q.Y, Q.Z, Q.W);
	}
	// Tamaño en metros (ancho X, alto Y, fondo Z) a cm del motor
	inline FVector Size(double X, double Y, double Z) { return FVector(Z, X, Y) * 100.0; }
}
