#include "RCGame/RCBurst.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "RCGame/RCAssets.h"

ARCBurst::ARCBurst()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

void ARCBurst::BeginPlay()
{
	Super::BeginPlay();
	const FColor Colors[] = {FColor(217, 185, 140), FColor(255, 194, 31), FColor(217, 67, 47), FColor(255, 198, 55), FColor(31, 154, 160), FColor(255, 243, 214), FColor(245, 139, 181)};
	for (const FColor& Color : Colors) Materials.Add(RCAssets::Tinted(this, FLinearColor(Color)));
	UStaticMesh* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	constexpr int32 PoolSize = 96;
	for (int32 Index = 0; Index < PoolSize; ++Index)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCastShadow(false);
		Mesh->SetupAttachment(Root);
		if (Sphere) Mesh->SetStaticMesh(Sphere);
		Mesh->SetVisibility(false);
		Mesh->RegisterComponent();
		Pool.Add(Mesh);
	}
	Particles.SetNum(PoolSize);
}

void ARCBurst::Emit(int32 Count, double X, double Y, double Z, const FRCBurstParams& Params)
{
	for (int32 Index = 0; Index < Particles.Num() && Count > 0; ++Index)
	{
		FParticle& P = Particles[Index];
		if (P.Life > 0) continue;
		--Count;
		const double Angle = FMath::FRand() * 2.0 * UE_DOUBLE_PI, Speed = Params.Speed * (0.4 + FMath::FRand());
		P.X = X;
		P.Y = Y;
		P.Z = Z;
		P.VX = FMath::Cos(Angle) * Speed;
		P.VZ = FMath::Sin(Angle) * Speed;
		P.VY = Params.Up * (0.3 + FMath::FRand());
		P.Gravity = Params.Gravity;
		P.Size = Params.Size;
		P.Life = P.Max = Params.Life * (0.6 + FMath::FRand() * 0.6);
		if (Materials.IsValidIndex(Params.Color) && Materials[Params.Color]) Pool[Index]->SetMaterial(0, Materials[Params.Color]);
		Pool[Index]->SetVisibility(true);
	}
}

void ARCBurst::Update(double Dt)
{
	for (int32 Index = 0; Index < Particles.Num(); ++Index)
	{
		FParticle& P = Particles[Index];
		if (P.Life <= 0) continue;
		P.Life -= Dt;
		if (P.Life <= 0)
		{
			Pool[Index]->SetVisibility(false);
			continue;
		}
		P.VY -= P.Gravity * Dt;
		P.X += P.VX * Dt;
		P.Y += P.VY * Dt;
		P.Z += P.VZ * Dt;
		// Size es un radio en metros; la esfera del motor mide 1 m de diámetro
		const double Scale = 2.0 * P.Size * FMath::Min(1.0, P.Life / P.Max * 2.0);
		Pool[Index]->SetRelativeTransform(FTransform(FQuat::Identity, RCConv::Position(P.X, P.Y, P.Z), FVector(Scale)));
	}
}
