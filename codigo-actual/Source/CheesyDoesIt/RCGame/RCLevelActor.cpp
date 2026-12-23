#include "RCGame/RCLevelActor.h"

#include "Components/SceneComponent.h"
#include "Materials/MaterialInterface.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RCGame/RCAssets.h"
#include "CheesyDoesIt.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace RCLevelJson
{
	using FObj = TSharedPtr<FJsonObject>;

	static double Num(const FObj& Object, const TCHAR* Key, double Default = 0)
	{
		double Value = Default;
		Object->TryGetNumberField(Key, Value);
		return Value;
	}

	static FString Str(const FObj& Object, const TCHAR* Key)
	{
		FString Value;
		Object->TryGetStringField(Key, Value);
		return Value;
	}

	static FObj Child(const FObj& Object, const TCHAR* Key)
	{
		const FObj* Value = nullptr;
		return Object->TryGetObjectField(Key, Value) && Value ? *Value : FObj();
	}

	static TArray<FObj> List(const FObj& Object, const TCHAR* Key)
	{
		TArray<FObj> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Object->TryGetArrayField(Key, Values) && Values)
		{
			for (const TSharedPtr<FJsonValue>& Value : *Values)
			{
				const FObj* Item = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Item) && Item && Item->IsValid()) Out.Add(*Item);
			}
		}
		return Out;
	}

	static rc::Respawn Spot(const FObj& Object)
	{
		rc::Respawn Out;
		Out.X = Num(Object, TEXT("x"));
		Out.Y = Num(Object, TEXT("y"));
		Out.Z = Num(Object, TEXT("z"));
		Out.Yaw = Num(Object, TEXT("yaw"));
		Out.R = Num(Object, TEXT("r"), 3.2);
		return Out;
	}
}

ARCLevelActor::ARCLevelActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

void ARCLevelActor::Clear()
{
	MoverParts.Reset();
	SpinnerParts.Reset();
	BitParts.Reset();
	CupPart = nullptr;
	Cables.Reset();
	WheelParts.Reset();
	Chimneys.Reset();
	SackPart = SackRope = nullptr;
	Smoke = nullptr;
	PulleyMover = -1;
	bDuel = false;
	Starts.clear();
	Arches.clear();
	ArchParts.Reset();
	SimWorld = rc::World();
	TArray<USceneComponent*> Old;
	GetComponents(Old);
	for (USceneComponent* Component : Old)
	{
		if (Component && Component != Root) Component->DestroyComponent();
	}
}

void ARCLevelActor::Load(const FString& LevelId)
{
	Clear();
	if (!ReadJson(LevelId))
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("No se pudo leer Content/Data/%s.json: uso una plataforma de emergencia."), *LevelId);
		Clear();
		rc::Collider Ground;
		Ground.X0 = -4;
		Ground.X1 = 4;
		Ground.Z0 = -30;
		Ground.Z1 = 4;
		Ground.Bot = -0.6;
		SimWorld.Cols.push_back(Ground);
		SimWorld.Finish.bValid = true;
		SimWorld.Finish.Z = -26;
		SimWorld.Finish.R = 1.5;
	}

	const FString StaticMesh = LevelId.StartsWith(TEXT("cielo")) ? *(TEXT("SM_Cielo") + LevelId.RightChop(5) + TEXT("_Static")) : LevelId == TEXT("japon") ? TEXT("SM_Japon_Static") : LevelId == TEXT("china") ? TEXT("SM_China_Static") : LevelId == TEXT("abuela") ? TEXT("SM_Abuela_Static") : LevelId == TEXT("cocina") ? TEXT("SM_Cocina_Static") : LevelId == TEXT("paris") ? TEXT("SM_Paris_Static") : LevelId == TEXT("madrid") ? TEXT("SM_Madrid_Static") : LevelId == TEXT("relojero") ? TEXT("SM_Taller_Static") : LevelId == TEXT("cueva") ? TEXT("SM_Cueva_Static") : LevelId == TEXT("puerto") ? TEXT("SM_Puerto_Static") : TEXT("SM_Nubes_Static");
	if (SimWorld.Cols.size() > 1 && RCAssets::MeshExists(StaticMesh)) RCAssets::AddPart(this, Root, StaticMesh, FRCFallback());
	else
	{
		UE_LOG(LogCheesyDoesIt, Warning, TEXT("Falta la malla %s: dibujo las cajas de colisión."), *StaticMesh);
		BuildFallbackGeometry();
	}

	for (const rc::Bit& Bit : SimWorld.Bits)
	{
		FRCFallback Shape;
		Shape.Size = FVector(16, 40, 24);
		Shape.Color = FLinearColor(1.f, 0.55f, 0.02f);
		USceneComponent* Part = RCAssets::AddPart(this, Root, TEXT("SM_Bit"), Shape);
		Part->SetRelativeLocation(RCConv::Position(Bit.X, Bit.Y, Bit.Z));
		BitParts.Add(Part);
	}
	if (SimWorld.Finish.bValid)
	{
		FRCFallback Shape;
		Shape.Shape = ERCBasic::Cylinder;
		Shape.Size = FVector(50, 50, 86);
		Shape.Offset = FVector(0, 0, 43);
		Shape.Color = FLinearColor(1.f, 0.55f, 0.02f);
		CupPart = RCAssets::AddPart(this, Root, TEXT("SM_Cup"), Shape);
	}
	if (LevelId == TEXT("paris")) DressParis();
	if (bDuel) DressDuel();
	UpdateVisuals(0);
}

bool ARCLevelActor::ReadJson(const FString& LevelId)
{
	using namespace RCLevelJson;

	FString Text;
	const FString File = FPaths::ProjectContentDir() / TEXT("Data") / (LevelId + TEXT(".json"));
	if (!FFileHelper::LoadFileToString(Text, *File)) return false;
	FObj Json;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid()) return false;

	SimWorld.Floor = Num(Json, TEXT("floor"), -7);
	SimWorld.Drop = Num(Json, TEXT("drop"), 0);
	if (const FObj Start = Child(Json, TEXT("start")); Start.IsValid()) SimWorld.Start = Spot(Start);
	if (const FObj Finish = Child(Json, TEXT("goal")); Finish.IsValid())
	{
		SimWorld.Finish.bValid = true;
		SimWorld.Finish.X = Num(Finish, TEXT("x"));
		SimWorld.Finish.Y = Num(Finish, TEXT("y"));
		SimWorld.Finish.Z = Num(Finish, TEXT("z"));
		SimWorld.Finish.R = Num(Finish, TEXT("r"), 1.5);
	}
	if (const FObj Cup = Child(Json, TEXT("cup")); Cup.IsValid()) // copa del lugar: apartada de la meta y más grande
	{
		CupAt = {Num(Cup, TEXT("x")), Num(Cup, TEXT("y")), Num(Cup, TEXT("z"))};
		CupSize = Num(Cup, TEXT("s"), 1);
	}
	bDuel = Str(Json, TEXT("mode")) == TEXT("duel");
	for (const FObj& Item : List(Json, TEXT("starts"))) Starts.push_back(Spot(Item));
	for (const FObj& Item : List(Json, TEXT("arches"))) Arches.push_back({Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z")), Num(Item, TEXT("r"))});
	for (const FObj& Item : List(Json, TEXT("checks"))) SimWorld.Checks.push_back(Spot(Item));
	for (const FObj& Item : List(Json, TEXT("bits")))
	{
		rc::Bit Bit;
		Bit.X = Num(Item, TEXT("x"));
		Bit.Y = Num(Item, TEXT("y"));
		Bit.Z = Num(Item, TEXT("z"));
		SimWorld.Bits.push_back(Bit);
	}
	for (const FObj& Item : List(Json, TEXT("movers")))
	{
		rc::Mover Mover;
		Mover.Amp = Num(Item, TEXT("amp"));
		Mover.W = Num(Item, TEXT("w"));
		if (Str(Item, TEXT("kind")) == TEXT("pendulum"))
		{
			Mover.Kind = rc::EMover::Pendulum;
			Mover.X = Num(Item, TEXT("x"));
			Mover.Y = Num(Item, TEXT("y"));
			Mover.Z = Num(Item, TEXT("z"));
			Mover.L = FMath::Max(Num(Item, TEXT("L"), 5), FMath::Max(0.1, FMath::Abs(Mover.Amp)));
			Mover.Ph = Num(Item, TEXT("ph"));
		}
		else if (Str(Item, TEXT("kind")) == TEXT("pulley") || Str(Item, TEXT("kind")) == TEXT("balloon"))
		{
			const bool bPulley = Str(Item, TEXT("kind")) == TEXT("pulley");
			Mover.Kind = bPulley ? rc::EMover::Pulley : rc::EMover::Balloon;
			Mover.Range = Num(Item, TEXT("range"), bPulley ? 3 : 14);
			Mover.VMax = Num(Item, TEXT("vmax"), bPulley ? 2.4 : 4.6);
			Mover.Acc = Num(Item, TEXT("acc"), bPulley ? 4.5 : 3);
			Mover.Wait = Num(Item, TEXT("wait"), bPulley ? 2.5 : 1.6);
			Item->TryGetBoolField(TEXT("sack"), Mover.bSack);
		}
		else if (Str(Item, TEXT("kind")) == TEXT("sink"))
		{
			Mover.Kind = rc::EMover::Sink;
			Mover.Axis = 1;
			Mover.Ph = Num(Item, TEXT("ph"));
			Mover.Beat = FMath::Max(Num(Item, TEXT("beat"), 1), 0.01);
			Mover.Cycle = FMath::Max(Num(Item, TEXT("cycle"), 4), 0.01);
			Mover.Down = Num(Item, TEXT("down"), 1);
			Mover.Ramp = FMath::Max(Num(Item, TEXT("ramp"), 0.16), 0.01);
		}
		else if (Str(Item, TEXT("kind")) == TEXT("bellows"))
		{
			Mover.Kind = rc::EMover::Bellows;
			Mover.Axis = 2;
			Mover.Ph = Num(Item, TEXT("ph"));
			Mover.Beat = FMath::Max(Num(Item, TEXT("beat"), 1), 0.01);
			Mover.Open = FMath::Max(Num(Item, TEXT("open"), 1), 0.01);
			Mover.Hold = FMath::Max(Num(Item, TEXT("hold"), 1), 0.0);
			Mover.Shut = FMath::Max(Num(Item, TEXT("shut"), 1), 0.0);
		}
		else if (Str(Item, TEXT("kind")) == TEXT("glide"))
		{
			Mover.Kind = rc::EMover::Glide;
			Mover.X = Num(Item, TEXT("x"));
			Mover.Y = Num(Item, TEXT("y"));
			Mover.Z = Num(Item, TEXT("z"));
			Mover.Ph = Num(Item, TEXT("ph"));
			Mover.Beat = FMath::Max(Num(Item, TEXT("beat"), 1), 0.01);
			Mover.Cycle = FMath::Max(Num(Item, TEXT("cycle"), 4), 0.01);
			Mover.Start = Num(Item, TEXT("start"));
			Mover.Open = FMath::Max(Num(Item, TEXT("open"), 1), 0.01);
			Mover.Hold = FMath::Max(Num(Item, TEXT("hold"), 1), 0.0);
			Mover.Shut = FMath::Max(Num(Item, TEXT("shut"), 1), 0.01);
			Item->TryGetBoolField(TEXT("back"), Mover.bBack);
		}
		else if (Str(Item, TEXT("kind")) == TEXT("sway"))
		{
			Mover.Kind = rc::EMover::Sway;
			Mover.X = Num(Item, TEXT("x"));
			Mover.Y = Num(Item, TEXT("y"));
			Mover.Z = Num(Item, TEXT("z"));
			Mover.Ph = Num(Item, TEXT("ph"));
			Mover.Beat = FMath::Max(Num(Item, TEXT("beat"), 1), 0.01);
			Mover.Cycle = FMath::Max(Num(Item, TEXT("cycle"), 8), 0.01);
			Mover.Lag = Num(Item, TEXT("lag"));
		}
		else if (Str(Item, TEXT("kind")) == TEXT("pulleyMate")) Mover.Kind = rc::EMover::PulleyMate;
		else
		{
			const FString Axis = Str(Item, TEXT("axis"));
			Mover.Axis = Axis == TEXT("x") ? 0 : Axis == TEXT("y") ? 1 : 2;
		}
		SimWorld.Movers.push_back(Mover);
	}
	const int32 MoverCount = static_cast<int32>(SimWorld.Movers.size());
	// una polea necesita su segunda cesta justo detrás en la lista
	for (int32 I = 0; I < MoverCount; ++I)
	{
		if (SimWorld.Movers[I].Kind == rc::EMover::Pulley && (I + 1 >= MoverCount || SimWorld.Movers[I + 1].Kind != rc::EMover::PulleyMate)) return false;
	}
	for (const FObj& Item : List(Json, TEXT("cols")))
	{
		rc::Collider Col;
		const FString Type = Str(Item, TEXT("t"));
		Col.Shape = Type == TEXT("c") ? rc::EShape::Cylinder : Type == TEXT("s") ? rc::EShape::Sphere : rc::EShape::Box;
		Col.X0 = Num(Item, TEXT("x0"));
		Col.X1 = Num(Item, TEXT("x1"));
		Col.Z0 = Num(Item, TEXT("z0"));
		Col.Z1 = Num(Item, TEXT("z1"));
		Col.Y0 = Num(Item, TEXT("y0"));
		Col.Y1 = Num(Item, TEXT("y1"), Col.Y0);
		Col.Bot = Num(Item, TEXT("bot"));
		Col.CX = Num(Item, TEXT("cx"));
		Col.CY = Num(Item, TEXT("cy"));
		Col.CZ = Num(Item, TEXT("cz"));
		Col.R = Num(Item, TEXT("r"));
		Item->TryGetBoolField(TEXT("lost"), Col.bLost);
		const int32 Index = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		Col.Mover = Index >= 0 && Index < MoverCount ? Index : -1;
		SimWorld.Cols.push_back(Col);
	}
	if (SimWorld.Cols.empty()) return false;

	for (const FObj& Item : List(Json, TEXT("moverMeshes")))
	{
		const int32 Index = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		if (Index < 0 || Index >= MoverCount) continue;
		FRCFallback Shape;
		Shape.Color = FLinearColor(0.02f, 0.3f, 0.32f);
		for (const rc::Collider& Col : SimWorld.Cols)
		{
			if (Col.Mover != Index) continue;
			if (Col.Shape == rc::EShape::Sphere)
			{
				Shape.Shape = ERCBasic::Sphere;
				Shape.Size = FVector(Col.R * 200);
				Shape.Offset = FVector(0, 0, -100 * SimWorld.Movers[Index].L);
			}
			else
			{
				const bool bBox = Col.Shape == rc::EShape::Box;
				const double High = Col.Y0 - Col.Bot;
				Shape.Shape = bBox ? ERCBasic::Cube : ERCBasic::Cylinder;
				Shape.Size = bBox ? RCConv::Size(Col.X1 - Col.X0, High, Col.Z1 - Col.Z0) : RCConv::Size(Col.R * 2, High, Col.R * 2);
				Shape.Offset = FVector(0, 0, -50 * High);
			}
			break;
		}
		FMoverPart Part;
		Part.Mover = Index;
		Part.Base = rc::Vec3{Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))};
		const FString MeshName = Str(Item, TEXT("mesh"));
		Part.Part = RCAssets::AddPart(this, Root, MeshName, Shape);
		MoverParts.Add(Part);
	}
	for (const FObj& Item : List(Json, TEXT("spinners")))
	{
		FRCFallback Shape;
		Shape.Size = FVector(10, 600, 40);
		Shape.Color = FLinearColor(0.9f, 0.8f, 0.55f);
		FSpinnerPart Part;
		Part.Part = RCAssets::AddPart(this, Root, Str(Item, TEXT("mesh")), Shape);
		Part.Part->SetRelativeLocation(RCConv::Position(Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))));
		Part.Speed = Num(Item, TEXT("speed"));
		Part.Phase = Num(Item, TEXT("phase"));
		SpinnerParts.Add(Part);
	}
	return true;
}

void ARCLevelActor::DressDuel()
{
	// [plaza] el haz, el aro y la luz sobre la tarima los pone ARCVals, que los hace latir con el vals
	for (const rc::Arch& Arch : Arches)
	{
		FArchPart Part;
		const FVector At = RCConv::Position(Arch.X, Arch.Y, Arch.Z);
		Part.Off = RCAssets::AddPart(this, Root, TEXT("SM_Madrid_ArcoOff"), FRCFallback());
		Part.Off->SetRelativeLocation(At);
		Part.On = RCAssets::AddPart(this, Root, TEXT("SM_Madrid_ArcoOn"), FRCFallback());
		Part.On->SetRelativeLocation(At);
		ArchParts.Add(Part);
		LightArch(ArchParts.Num() - 1, false);
	}
}

void ARCLevelActor::LightArch(int32 Index, bool bOn, bool bStrum)
{
	if (!ArchParts.IsValidIndex(Index)) return;
	FArchPart& Part = ArchParts[Index];
	Part.Off->SetVisibility(!bOn, true);
	Part.On->SetVisibility(bOn, true);
	if (Part.bLit && !bOn && bStrum) ++Strums;
	Part.bLit = bOn;
}

void ARCLevelActor::BuildFallbackGeometry()
{
	const FLinearColor Colors[] = {FLinearColor(0.55f, 0.3f, 0.12f), FLinearColor(0.58f, 0.06f, 0.03f), FLinearColor(0.02f, 0.28f, 0.3f), FLinearColor(0.8f, 0.4f, 0.03f)};
	int32 Count = 0;
	for (const rc::Collider& Col : SimWorld.Cols)
	{
		if (Col.Mover >= 0 || Col.Shape == rc::EShape::Sphere) continue;
		FRCFallback Shape;
		Shape.Color = Colors[Count++ % UE_ARRAY_COUNT(Colors)];
		const double High = FMath::Max(0.05, Col.Y0 - Col.Bot);
		FVector Center;
		if (Col.Shape == rc::EShape::Cylinder)
		{
			Shape.Shape = ERCBasic::Cylinder;
			Shape.Size = RCConv::Size(Col.R * 2, High, Col.R * 2);
			Center = RCConv::Position(Col.CX, Col.Y0 - High / 2, Col.CZ);
		}
		else
		{
			// la rampa sube de Y0 en Z1 a Y1 en Z0, o sea hacia +X del motor
			const double Depth = Col.Z1 - Col.Z0, Rise = Col.Y1 - Col.Y0;
			Shape.Size = RCConv::Size(Col.X1 - Col.X0, High, FMath::Sqrt(Depth * Depth + Rise * Rise));
			Shape.Rotation = FRotator(FMath::RadiansToDegrees(FMath::Atan2(Rise, Depth)), 0, 0);
			Center = RCConv::Position((Col.X0 + Col.X1) / 2, Col.Y0 + Rise / 2 - High / 2, (Col.Z0 + Col.Z1) / 2);
		}
		RCAssets::AddBasic(this, Root, Shape)->SetRelativeLocation(Center);
	}
}

void ARCLevelActor::UpdateVisuals(double Time)
{
	for (const FMoverPart& Item : MoverParts)
	{
		const rc::Mover& Mover = SimWorld.Movers[Item.Mover];
		Item.Part->SetRelativeLocationAndRotation(
			RCConv::Position(Item.Base.X + Mover.OX, Item.Base.Y + Mover.OY, Item.Base.Z + Mover.OZ),
			RCConv::Rotation(rc::Vec3{0, 0, Mover.Angle}));
	}
	UpdateParis(Time);
	for (const FSpinnerPart& Item : SpinnerParts)
	{
		Item.Part->SetRelativeRotation(RCConv::Rotation(rc::Vec3{0, 0, Time * Item.Speed + Item.Phase}));
	}
	for (int32 Index = 0; Index < BitParts.Num(); ++Index)
	{
		const rc::Bit& Bit = SimWorld.Bits[Index];
		USceneComponent* Part = BitParts[Index];
		Part->SetVisibility(!Bit.bGot, true);
		if (Bit.bGot) continue;
		Part->SetRelativeLocationAndRotation(
			RCConv::Position(Bit.X, Bit.Y + FMath::Sin(Time * 2.4 + Bit.Z) * 0.08, Bit.Z),
			RCConv::Rotation(rc::Vec3{0, Time * 2 + Bit.X, 0}));
	}
	if (CupPart && CupSize > 0)
	{
		CupPart->SetRelativeLocationAndRotation(RCConv::Position(CupAt.X, CupAt.Y + FMath::Sin(Time * 1.6) * 0.12, CupAt.Z), RCConv::Rotation(rc::Vec3{0, Time * 0.9, 0}));
		CupPart->SetRelativeScale3D(FVector(CupSize));
	}
	else if (CupPart)
	{
		const rc::Goal& Goal = SimWorld.Finish;
		CupPart->SetRelativeLocationAndRotation(
			RCConv::Position(Goal.X, Goal.Y + 0.25 + FMath::Sin(Time * 2) * 0.08, Goal.Z),
			RCConv::Rotation(rc::Vec3{0, Time * 1.3, 0}));
	}
}
