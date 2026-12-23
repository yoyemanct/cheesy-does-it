// Lo que París lleva además de SM_Paris_Static. Medidas en metros y ejes del prototipo (X derecha, Y arriba, -Z adelante).
#include "RCGame/RCLevelActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace RCParis
{
	constexpr double Knot = 9.4;         // nudo de las cuerdas de la cesta, sobre su piso
	constexpr double WheelY = 15.6, WheelZ = -87.7, WheelR = 1.0;
	constexpr double SackHigh = 10.5;    // donde espera el saco
	constexpr double SackTall = 1.6;
	constexpr int32 Puffs = 5;           // bocanadas por chimenea
	constexpr double PuffLife = 6.5;

	static UMaterialInterface* Material(const TCHAR* Name)
	{
		UMaterialInterface* Found = LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Materials/%s.%s"), Name, Name));
		if (!Found) UE_LOG(LogCheesyDoesIt, Error, TEXT("Falta %s: ejecuta Content/Python/make_paris_materials.py."), Name);
		return Found;
	}
}

UMaterialInterface* ARCLevelActor::Paint(const FLinearColor& Color, float Rough)
{
	const FString Key = Color.ToString() + FString::SanitizeFloat(Rough);
	if (const TObjectPtr<UMaterialInterface>* Found = Paints.Find(Key)) return *Found;
	UMaterialInterface* Base = RCParis::Material(TEXT("M_RCSimple"));
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Base, this);
	Made->SetVectorParameterValue(TEXT("Color"), Color);
	Made->SetScalarParameterValue(TEXT("Rough"), Rough);
	Paints.Add(Key, Made);
	return Made;
}

void ARCLevelActor::DressParis()
{
	using namespace RCParis;
	if (RCAssets::MeshExists(TEXT("SM_Paris_Ciudad"))) RCAssets::AddPart(this, Root, TEXT("SM_Paris_Ciudad"), FRCFallback());

	FString Text;
	TSharedPtr<FJsonObject> Json;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Data/paris_extra.json"))) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) || !Json.IsValid())
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("No se pudo leer Content/Data/paris_extra.json: París va sin agua, halos ni humo."));
	}
	else
	{
		double Level = -66;
		Json->TryGetNumberField(TEXT("agua"), Level);
		FRCFallback Water;
		Water.Size = RCConv::Size(4000, 1, 2100);
		Water.Offset = RCConv::Position(110, Level - 0.5, -720);
		Water.Material = Material(TEXT("M_RCWater"));
		Water.bShadow = false;
		if (Water.Material) RCAssets::AddBasic(this, Root, Water);

		// halos: esferas aditivas que se apagan hacia el borde, un solo dibujo por color y ninguna luz
		TMap<FString, TArray<FTransform>> Halos;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Json->TryGetArrayField(TEXT("halos"), Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject> Item = Value->AsObject();
				if (!Item) continue;
				Halos.FindOrAdd(Item->GetStringField(TEXT("c"))).Add(FTransform(FQuat::Identity,
					RCConv::Position(Item->GetNumberField(TEXT("x")), Item->GetNumberField(TEXT("y")), Item->GetNumberField(TEXT("z"))), FVector(Item->GetNumberField(TEXT("r")))));
			}
		}
		if (UMaterialInterface* Base = Halos.Num() ? Material(TEXT("M_RCGlow")) : nullptr)
		{
			for (const TPair<FString, TArray<FTransform>>& Group : Halos)
			{
				FRCFallback Ball;
				Ball.Shape = ERCBasic::Sphere;
				Ball.bShadow = false;
				UMaterialInstanceDynamic* Glow = UMaterialInstanceDynamic::Create(Base, this);
				Glow->SetVectorParameterValue(TEXT("Color"), FLinearColor(FColor::FromHex(Group.Key)));
				Ball.Material = Glow;
				RCAssets::AddInstances(this, Root, Ball, Group.Value);
			}
		}
		if (Json->TryGetArrayField(TEXT("humo"), Values))
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const TSharedPtr<FJsonObject> Item = Value->AsObject();
				if (Item) Chimneys.Add({rc::Vec3{Item->GetNumberField(TEXT("x")), Item->GetNumberField(TEXT("y")), Item->GetNumberField(TEXT("z"))}, Item->GetNumberField(TEXT("s"))});
			}
		}
		FRCFallback Puff;
		Puff.Shape = ERCBasic::Sphere;
		Puff.bShadow = false;
		Puff.Material = Chimneys.Num() ? Material(TEXT("M_RCSmoke")) : nullptr;
		if (Puff.Material)
		{
			TArray<FTransform> Copies;
			Copies.Init(FTransform::Identity, Chimneys.Num() * Puffs);
			Smoke = RCAssets::AddInstances(this, Root, Puff, Copies);
			Smoke->SetNumCustomDataFloats(1);
		}
	}

	// --- polea: ruedas, tramo recto de cuerda sobre cada cesta y saco que cae en la segunda
	const FLinearColor Rope(0.33f, 0.19f, 0.09f);
	for (const FMoverPart& Item : MoverParts)
	{
		const rc::EMover Kind = SimWorld.Movers[Item.Mover].Kind;
		if (Kind != rc::EMover::Pulley && Kind != rc::EMover::PulleyMate) continue;
		USceneComponent* Wheel = RCAssets::AddPart(this, Root, TEXT("SM_Paris_Rueda"), FRCFallback());
		Wheel->SetRelativeLocation(RCConv::Position(Item.Base.X, WheelY, WheelZ));
		WheelParts.Add(Wheel);
		FRCFallback Shape;
		Shape.Shape = ERCBasic::Cylinder;
		Shape.Size = FVector(8, 8, 100);
		Shape.Offset = FVector(0, 0, 50);
		Shape.Material = Paint(Rope);
		FCablePart Cable;
		Cable.Part = RCAssets::AddBasic(this, Root, Shape);
		Cable.Mover = Item.Mover;
		Cable.Foot = rc::Vec3{Item.Base.X, Item.Base.Y + Knot, Item.Base.Z};
		Cable.Top = WheelY - WheelR + 0.1;
		Cables.Add(Cable);
		if (Kind == rc::EMover::Pulley) { PulleyMover = Item.Mover; continue; }
		SackPart = RCAssets::AddPart(this, Root, TEXT("SM_Paris_Saco"), FRCFallback());
		Shape.Size = FVector(5, 5, 100);
		SackRope = RCAssets::AddBasic(this, Root, Shape);
		SackRope->SetRelativeLocation(RCConv::Position(Item.Base.X, SackHigh + SackTall - 0.05, Item.Base.Z));
		SackRope->SetRelativeScale3D(FVector(1, 1, Cable.Foot.Y - SackHigh - SackTall + 0.05));
	}
	SackY = SackHigh;
	SackV = LastTime = 0;
}

void ARCLevelActor::UpdateParis(double Time)
{
	using namespace RCParis;
	const double Dt = FMath::Clamp(Time - LastTime, 0.0, 0.05);
	LastTime = Time;
	for (const FCablePart& Cable : Cables)
	{
		const double Y = Cable.Foot.Y + SimWorld.Movers[Cable.Mover].OY;
		Cable.Part->SetRelativeLocation(RCConv::Position(Cable.Foot.X, Y, Cable.Foot.Z));
		Cable.Part->SetRelativeScale3D(FVector(1, 1, FMath::Max(0.01, Cable.Top - Y)));
	}
	if (PulleyMover >= 0)
	{
		const rc::Mover& Pulley = SimWorld.Movers[PulleyMover];
		for (USceneComponent* Wheel : WheelParts) Wheel->SetRelativeRotation(RCConv::Rotation(rc::Vec3{0, 0, Pulley.Pos * 1.17}));
		if (SackPart && Cables.Num() == 2)
		{
			const rc::Vec3& Foot = Cables[1].Foot;
			const double Rest = Foot.Y - Knot - Pulley.Pos; // piso de la segunda cesta
			if (Pulley.bSackDown)
			{
				SackV += 17 * Dt;
				SackY = FMath::Max(Rest, SackY - SackV * Dt);
				if (SackY <= Rest) SackV = 0;
			}
			else
			{
				SackV = 0;
				SackY = FMath::Min(SackHigh, SackY + 6 * Dt);
			}
			SackPart->SetRelativeLocation(RCConv::Position(Foot.X, SackY, Foot.Z));
			SackRope->SetVisibility(SackY > SackHigh - 0.02, true);
		}
	}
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
				const double Rise = Age * 9 * Item.Size, Drift = Age * Age * 3.2 * Item.Size;
				Copies.Add(FTransform(FQuat::Identity,
					RCConv::Position(Item.At.X + Drift + FMath::Sin(Age * 7 + Index) * 0.25 * Age, Item.At.Y + Rise, Item.At.Z + FMath::Sin(Age * 5 + Puff) * 0.2 * Age),
					FVector(0.7 + 2.6 * Age, 0.7 + 2.6 * Age, 1.1 + 3.0 * Age) * Item.Size));
				Smoke->SetCustomDataValue(Copies.Num() - 1, 0, static_cast<float>(FMath::Min(1.0, Age * 8) * FMath::Square(1 - Age)), false);
			}
		}
		Smoke->BatchUpdateInstancesTransforms(0, Copies, false, true, true);
	}
}