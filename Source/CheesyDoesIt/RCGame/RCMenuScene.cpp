#include "RCGame/RCMenuScene.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace RCMenuSceneFile
{
	constexpr int32 Puffs = 5; // bocanadas por chimenea, como en París
	constexpr double PuffLife = 6.5;
	constexpr int32 BirdCount = 3;

	static UMaterialInterface* Material(const TCHAR* Name)
	{
		const FString Package = FString(TEXT("/Game/Materials/")) + Name;
		if (!FPackageName::DoesPackageExist(Package))
		{
			UE_LOG(LogCheesyDoesIt, Warning, TEXT("[Menu] Falta el material %s: su adorno no sale o no late."), Name);
			return nullptr;
		}
		return LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name));
	}

	static double Num(const TSharedPtr<FJsonObject>& Item, const TCHAR* Key, double Default = 0)
	{
		double Value = Default;
		Item->TryGetNumberField(Key, Value);
		return Value;
	}

	static rc::Vec3 Point(const TSharedPtr<FJsonObject>& Item)
	{
		return rc::Vec3{Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))};
	}

	static TArray<TSharedPtr<FJsonObject>> List(const TSharedPtr<FJsonObject>& Json, const TCHAR* Key)
	{
		TArray<TSharedPtr<FJsonObject>> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Json->TryGetArrayField(Key, Values)) return Out;
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject> Item = Value->AsObject();
			if (Item.IsValid()) Out.Add(Item);
		}
		return Out;
	}

	// UN dos tres del vals: 1 en el golpe fuerte
	static double Pulse(double Time, double Beat)
	{
		const double B = FMath::Frac(Time / Beat);
		return FMath::Exp(-B * 5) + 0.45 * FMath::Exp(-FMath::Frac(B + 2.0 / 3) * 7) + 0.45 * FMath::Exp(-FMath::Frac(B + 1.0 / 3) * 7);
	}
}

ARCMenuScene::ARCMenuScene()
{
	PrimaryActorTick.bCanEverTick = false; // lo mueve ARCGameMode
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void ARCMenuScene::BeginPlay()
{
	Super::BeginPlay();
	bReady = Build();
	SetActorHiddenInGame(true); // ARCGameMode la muestra solo en el menú
}

bool ARCMenuScene::Build()
{
	using namespace RCMenuSceneFile;
	FString Text;
	TSharedPtr<FJsonObject> Json;
	const TSharedPtr<FJsonObject>* Place = nullptr;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/menu_escena.json")))
		|| !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) || !Json.IsValid()
		|| !Json->TryGetObjectField(TEXT("ancla"), Place) || !RCAssets::MeshExists(TEXT("SM_Menu_Tejados")))
	{
		UE_LOG(LogCheesyDoesIt, Warning, TEXT("[Menu] Sin menu_escena.json o sin SM_Menu_Tejados: el menú usa la salida del nivel."));
		return false;
	}
	Anchor = Point(*Place);
	Facing = Num(*Place, TEXT("rot"));
	Rocking = Num(*Place, TEXT("vaiven"), Rocking);
	Beat = FMath::Max(0.1, Num(Json, TEXT("compas_s"), Beat));

	if (USceneComponent* Roofs = RCAssets::AddPart(this, Root, TEXT("SM_Menu_Tejados"), FRCFallback())) LightWindows(*Roofs);

	// halos: un dibujo por color y ninguna luz
	TMap<FString, TArray<FTransform>> Halos;
	for (const TSharedPtr<FJsonObject>& Item : List(Json, TEXT("halos")))
	{
		Halos.FindOrAdd(Item->GetStringField(TEXT("c"))).Add(FTransform(FQuat::Identity, RCConv::Position(Point(Item)), FVector(Num(Item, TEXT("r"), 1))));
	}
	FRCFallback Ball;
	Ball.Shape = ERCBasic::Sphere;
	Ball.bShadow = false;
	if (UMaterialInterface* Base = Halos.Num() ? Material(TEXT("M_RCGlow")) : nullptr)
	{
		for (const TPair<FString, TArray<FTransform>>& Group : Halos)
		{
			UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(Base, this);
			Glow->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor::FromHex(Group.Key)));
			Ball.Material = Glow;
			RCAssets::AddInstances(this, Root, Ball, Group.Value);
		}
	}

	for (const TSharedPtr<FJsonObject>& Item : List(Json, TEXT("humo"))) Chimneys.Add({Point(Item), Num(Item, TEXT("escala"), 1)});
	Ball.Material = Chimneys.Num() ? Material(TEXT("M_RCSmoke")) : nullptr;
	if (Ball.Material)
	{
		TArray<FTransform> Copies;
		Copies.Init(FTransform::Identity, Chimneys.Num() * Puffs);
		Smoke = RCAssets::AddInstances(this, Root, Ball, Copies);
		Smoke->SetNumCustomDataFloats(1);
	}

	if (RCAssets::MeshExists(TEXT("SM_Menu_Paloma")) && RCAssets::MeshExists(TEXT("SM_Menu_Ala")))
	{
		for (int32 Index = 0; Index < BirdCount; ++Index)
		{
			FBird Bird;
			Bird.Body = RCAssets::AddPart(this, Root, TEXT("SM_Menu_Paloma"), FRCFallback());
			for (USceneComponent*& Wing : Bird.Wings) Wing = RCAssets::AddPart(this, Bird.Body, TEXT("SM_Menu_Ala"), FRCFallback());
			Bird.Wings[1]->SetRelativeScale3D(RCConv::Scale(rc::Vec3{-1, 1, 1}));
			Birds.Add(Bird);
		}
	}
	return true;
}

// M_RC_Luz (parámetros Color y Fuerza) llega con los niveles del vals. Sin él, quedan los materiales importados, sin latido.
void ARCMenuScene::LightWindows(USceneComponent& Joint)
{
	UMaterialInterface* Base = RCMenuSceneFile::Material(TEXT("M_RC_Luz"));
	UStaticMeshComponent* Part = Joint.GetNumChildrenComponents() > 0 ? Cast<UStaticMeshComponent>(Joint.GetChildComponent(0)) : nullptr;
	if (!Base || !Part) return;
	const TArray<FName> Slots = Part->GetMaterialSlotNames();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FString Name = Slots[Index].ToString();
		const bool bWindow = Name.Contains(TEXT("menuVentana"));
		if (!bWindow && !Name.Contains(TEXT("tjBulb"))) continue;
		UMaterialInstanceDynamic* Light = UMaterialInstanceDynamic::Create(Base, this);
		Light->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor::FromHex(bWindow ? TEXT("#ffb455") : TEXT("#ff9d2e"))));
		Light->SetScalarParameterValue(TEXT("Fuerza"), bWindow ? 1.15f : 1.8f);
		Part->SetMaterial(Index, Light);
		if (bWindow) Windows.Add(Light);
	}
}

void ARCMenuScene::Update(double Time)
{
	using namespace RCMenuSceneFile;
	for (UMaterialInstanceDynamic* Window : Windows) Window->SetScalarParameterValue(TEXT("Fuerza"), static_cast<float>(1.15 + 0.4 * Pulse(Time, Beat)));

	if (Smoke)
	{
		TArray<FTransform> Copies;
		Copies.Reserve(Chimneys.Num() * Puffs);
		for (int32 Index = 0; Index < Chimneys.Num(); ++Index)
		{
			const FChimney& Item = Chimneys[Index];
			for (int32 Puff = 0; Puff < Puffs; ++Puff)
			{
				const double Age = FMath::Frac(Time / PuffLife + static_cast<double>(Puff) / Puffs + Index * 0.37);
				Copies.Add(FTransform(FQuat::Identity,
					RCConv::Position(Item.At.X + Age * Age * 3.2 * Item.Size + FMath::Sin(Age * 7 + Index) * 0.25 * Age, Item.At.Y + Age * 9 * Item.Size, Item.At.Z + FMath::Sin(Age * 5 + Puff) * 0.2 * Age),
					FVector(0.7 + 2.6 * Age, 0.7 + 2.6 * Age, 1.1 + 3.0 * Age) * Item.Size));
				Smoke->SetCustomDataValue(Copies.Num() - 1, 0, static_cast<float>(FMath::Min(1.0, Age * 8) * FMath::Square(1 - Age)), false);
			}
		}
		Smoke->BatchUpdateInstancesTransforms(0, Copies, false, true, true);
	}

	// tres palomas cruzan el cielo una vez cada 24 compases
	const double Lap = FMath::Frac(Time / (Beat * 24));
	for (int32 Index = 0; Index < Birds.Num(); ++Index)
	{
		const FBird& Bird = Birds[Index];
		const double Way = Lap * 1.5 - Index * 0.05;
		const bool bFlying = Way > 0 && Way < 1;
		Bird.Body->SetVisibility(bFlying, true);
		if (!bFlying) continue;
		const double Angle = 0.72 - 1.07 * Way, Far = 44 + Index * 4;
		Bird.Body->SetRelativeLocationAndRotation(
			RCConv::Position(Anchor.X + FMath::Sin(Angle) * Far, Anchor.Y + 8.5 + Index * 1.1 + FMath::Sin(Way * 5 + Index) * 1.1, Anchor.Z - FMath::Cos(Angle) * Far),
			RCConv::Rotation(rc::Vec3{0, UE_DOUBLE_HALF_PI, FMath::Sin(Way * 9 + Index) * 0.12}));
		const double Flap = FMath::Sin(Time * UE_DOUBLE_TWO_PI * 2.8 + Index * 1.4) * 0.75;
		Bird.Wings[0]->SetRelativeRotation(RCConv::Rotation(rc::Vec3{0, 0, Flap}));
		Bird.Wings[1]->SetRelativeRotation(RCConv::Rotation(rc::Vec3{0, 0, -Flap}));
	}
}
