#include "RCGame/RCAssets.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "CheesyDoesIt.h"

namespace RCAssets
{
	static FString MeshPackage(const FString& MeshName) { return TEXT("/Game/Meshes/") + MeshName; }

	bool MeshExists(const FString& MeshName) { return FPackageName::DoesPackageExist(MeshPackage(MeshName)); }

	static UStaticMesh* LoadMesh(const FString& MeshName)
	{
		UStaticMesh* Mesh = nullptr;
		if (MeshExists(MeshName))
		{
			const FString Path = MeshPackage(MeshName) + TEXT(".") + MeshName;
			Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
		}
		if (!Mesh)
		{
			UE_LOG(LogCheesyDoesIt, Warning, TEXT("Falta la malla %s: uso una forma básica. Ejecuta Content/Python/import_assets.py."), *MeshName);
		}
		return Mesh;
	}

	static UStaticMesh* LoadBasic(ERCBasic Shape)
	{
		const TCHAR* Path = Shape == ERCBasic::Sphere ? TEXT("/Engine/BasicShapes/Sphere.Sphere")
			: Shape == ERCBasic::Cylinder ? TEXT("/Engine/BasicShapes/Cylinder.Cylinder")
			: Shape == ERCBasic::Plane ? TEXT("/Engine/BasicShapes/Plane.Plane")
			: TEXT("/Engine/BasicShapes/Cube.Cube");
		return LoadObject<UStaticMesh>(nullptr, Path);
	}

	UMaterialInterface* Tinted(UObject* Outer, const FLinearColor& Color)
	{
		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (!Base) return nullptr;
		UMaterialInstanceDynamic* Dynamic = UMaterialInstanceDynamic::Create(Base, Outer);
		if (Dynamic) Dynamic->SetVectorParameterValue(TEXT("Color"), Color);
		return Dynamic;
	}

	static USceneComponent* AddJoint(AActor* Owner, USceneComponent* Parent)
	{
		USceneComponent* Joint = NewObject<USceneComponent>(Owner);
		Joint->SetMobility(EComponentMobility::Movable);
		Joint->SetupAttachment(Parent);
		Owner->AddInstanceComponent(Joint);
		Joint->RegisterComponent();
		return Joint;
	}

	static UStaticMeshComponent* AddMesh(AActor* Owner, USceneComponent* Joint, UStaticMesh* Mesh)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Owner);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetupAttachment(Joint);
		if (Mesh) Component->SetStaticMesh(Mesh);
		Owner->AddInstanceComponent(Component);
		Component->RegisterComponent();
		return Component;
	}

	USceneComponent* AddBasic(AActor* Owner, USceneComponent* Parent, const FRCFallback& Shape)
	{
		USceneComponent* Joint = AddJoint(Owner, Parent);
		UStaticMeshComponent* Component = AddMesh(Owner, Joint, LoadBasic(Shape.Shape));
		Component->SetRelativeTransform(FTransform(Shape.Rotation, Shape.Offset, Shape.Size / 100.0));
		if (UMaterialInterface* Material = Shape.Material ? Shape.Material : Tinted(Owner, Shape.Color)) Component->SetMaterial(0, Material);
		Component->SetCastShadow(Shape.bShadow);
		return Joint;
	}

	UInstancedStaticMeshComponent* AddInstances(AActor* Owner, USceneComponent* Parent, const FRCFallback& Shape, const TArray<FTransform>& Copies)
	{
		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(Owner);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetCastShadow(Shape.bShadow);
		Component->SetupAttachment(Parent);
		Component->SetStaticMesh(LoadBasic(Shape.Shape));
		if (Shape.Material) Component->SetMaterial(0, Shape.Material);
		Owner->AddInstanceComponent(Component);
		Component->RegisterComponent();
		Component->AddInstances(Copies, false);
		return Component;
	}

	USceneComponent* AddPart(AActor* Owner, USceneComponent* Parent, const FString& MeshName, const FRCFallback& Fallback)
	{
		if (UStaticMesh* Mesh = LoadMesh(MeshName))
		{
			USceneComponent* Joint = AddJoint(Owner, Parent);
			AddMesh(Owner, Joint, Mesh);
			return Joint;
		}
		return AddBasic(Owner, Parent, Fallback);
	}
}
