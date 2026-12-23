#include "RCGame/RCValsActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCAudioSubsystem.h"
#include "RCGame/RCLevelActor.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace RCValsFile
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

	static TArray<FObj> List(const FObj& Object, const TCHAR* Key)
	{
		TArray<FObj> Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object->TryGetArrayField(Key, Values) || !Values) return Out;
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const FObj* Item = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Item) && Item && Item->IsValid()) Out.Add(*Item);
		}
		return Out;
	}

	static bool Point(const TArray<TSharedPtr<FJsonValue>>& Values, rc::Vec3& Out)
	{
		return Values.Num() == 3 && Values[0]->TryGetNumber(Out.X) && Values[1]->TryGetNumber(Out.Y) && Values[2]->TryGetNumber(Out.Z);
	}

	static rc::Place Where(const FObj& Item)
	{
		rc::Place Out;
		Out.X = Num(Item, TEXT("x"));
		Out.Y = Num(Item, TEXT("y"));
		Out.Z = Num(Item, TEXT("z"));
		Out.S = Num(Item, TEXT("s"), 1);
		Out.Yaw = Num(Item, TEXT("yaw"));
		return Out;
	}

	static FLinearColor Hex(const TCHAR* Text) { return FLinearColor(FColor::FromHex(Text)); }

	static UMaterialInterface* Material(const FString& Name)
	{
		const FString Package = TEXT("/Game/Materials/") + Name;
		UMaterialInterface* Found = FPackageName::DoesPackageExist(Package) ? LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
		if (!Found) UE_LOG(LogCheesyDoesIt, Warning, TEXT("Falta el material %s. Ejecuta Content/Python/create_vals_materials.py."), *Name);
		return Found;
	}

	static UStaticMesh* Mesh(const FString& Name)
	{
		const FString Package = TEXT("/Game/Meshes/") + Name;
		UStaticMesh* Found = FPackageName::DoesPackageExist(Package) ? LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
		if (!Found) UE_LOG(LogCheesyDoesIt, Warning, TEXT("Falta la malla %s."), *Name);
		return Found;
	}

	static const TCHAR* const ColorName = TEXT("Color");
	static const TCHAR* const StrengthName = TEXT("Fuerza");
	static const TCHAR* const WindowName = TEXT("EmissiveStrength"); // parámetro de los materiales que crea Interchange desde glTF
}

// ---------- disco que se hunde ----------
void FRCSinkDisc::Update(const rc::Mover& M, double Time)
{
	using namespace RCValsFile;
	const int32 Now = rc::Warned(M, Time) ? 1 : 0;
	if (Edge && Now != Shown)
	{
		Edge->SetVectorParameterValue(ColorName, Hex(Now ? TEXT("4fc3ff") : TEXT("ffc261")));
		Edge->SetScalarParameterValue(StrengthName, Now ? 2.f : 1.75f);
		Shown = Now;
	}
	if (bFold && Part)
	{
		// el choque baja, pero la tela se queda en su palo y se cierra
		const rc::Pose Fold = rc::Umbrella(rc::Sunk(M, Time));
		Part->SetRelativeLocation(RCConv::Position(Base.X, Base.Y + Fold.Pos.Y, Base.Z));
		Part->SetRelativeScale3D(RCConv::Scale(Fold.Scale));
	}
}

// ---------- creación ----------
ARCVals::ARCVals()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

void ARCVals::Clear()
{
	Discs.Reset();
	Cloths.Reset();
	Accordions.Reset();
	Metronomes.Reset();
	Notes.Reset();
	Windows.Reset();
	WindowBase.Reset();
	Steady = Bulb = Bulb2 = nullptr;
	Record = Horn = Dome = Sea = nullptr;
	Sky.Reset();
	HeardAt = -1;
	TArray<USceneComponent*> Old;
	GetComponents(Old);
	for (USceneComponent* Component : Old)
	{
		if (Component && Component != Root) Component->DestroyComponent();
	}
}

UStaticMeshComponent* ARCVals::AddShape(UStaticMesh* Mesh, UMaterialInterface* Material)
{
	if (!Mesh) return nullptr;
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetupAttachment(Root);
	Part->SetStaticMesh(Mesh);
	for (int32 Index = 0; Material && Index < Part->GetNumMaterials(); ++Index) Part->SetMaterial(Index, Material);
	AddInstanceComponent(Part);
	Part->RegisterComponent();
	return Part;
}

UStaticMeshComponent* ARCVals::AddMesh(const FString& MeshName, UMaterialInterface* Material)
{
	UStaticMeshComponent* Part = AddShape(RCValsFile::Mesh(MeshName), Material);
	if (Part && !Material) LightSlots(*Part);
	return Part;
}

UInstancedStaticMeshComponent* ARCVals::AddInstances(UStaticMesh* Mesh, UMaterialInterface* Material, int32 Floats)
{
	if (!Mesh || !Material) return nullptr;
	UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(false);
	Part->SetupAttachment(Root);
	Part->SetStaticMesh(Mesh);
	Part->SetMaterial(0, Material);
	Part->SetNumCustomDataFloats(Floats);
	AddInstanceComponent(Part);
	Part->RegisterComponent();
	return Part;
}

UMaterialInstanceDynamic* ARCVals::Light(const FLinearColor& Color, float Strength)
{
	UMaterialInterface* Base = RCValsFile::Material(TEXT("M_RC_Luz"));
	UMaterialInstanceDynamic* Made = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (Made)
	{
		Made->SetVectorParameterValue(RCValsFile::ColorName, Color);
		Made->SetScalarParameterValue(RCValsFile::StrengthName, Strength);
	}
	return Made;
}

// Cambia los materiales de luz por los nuestros, que pueden pasar de 1 y latir. Interchange pone al hueco el nombre del material glTF.
void ARCVals::LightSlots(UStaticMeshComponent& Part)
{
	const TArray<FName> Slots = Part.GetMaterialSlotNames();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		const FString Name = Slots[Index].ToString();
		if (Name.Contains(TEXT("M_ciLuz")) && Steady) Part.SetMaterial(Index, Steady);
		else if (Name.Contains(TEXT("M_tjBulb2")) && Bulb2) Part.SetMaterial(Index, Bulb2);
		else if (Name.Contains(TEXT("M_tjBulb")) && Bulb) Part.SetMaterial(Index, Bulb);
		else if (Name.Contains(TEXT("M_tjFac")))
		{
			// fachadas: solo late la fuerza de la ventana, el dibujo sigue siendo el importado
			UMaterialInstanceDynamic* Window = Part.CreateDynamicMaterialInstance(Index);
			float Base = 0;
			if (!Window) continue;
			if (Window->GetScalarParameterValue(FHashedMaterialParameterInfo(RCValsFile::WindowName), Base) && Base > 0)
			{
				Windows.Add(Window);
				WindowBase.Add(Base);
			}
			else UE_LOG(LogCheesyDoesIt, Warning, TEXT("%s no tiene el parámetro %s: sus ventanas no laten."), *Name, RCValsFile::WindowName);
		}
	}
}

void ARCVals::Put(USceneComponent* Part, const rc::Pose& Pose)
{
	if (!Part) return;
	const rc::Quat Q = rc::ToEngine(Pose.Rot);
	Part->SetRelativeTransform(FTransform(FQuat(Q.X, Q.Y, Q.Z, Q.W), RCConv::Position(Pose.Pos), RCConv::Scale(Pose.Scale)));
}

void ARCVals::Load(const FString& LevelId, ARCLevelActor& Level)
{
	using namespace RCValsFile;
	Clear();
	LevelActor = &Level;

	FString Text;
	FObj Json;
	const FString File = FPaths::ProjectContentDir() / TEXT("Data") / (LevelId + TEXT("_extra.json"));
	if (!FPaths::FileExists(File)) return;
	if (!FFileHelper::LoadFileToString(Text, *File) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) || !Json.IsValid())
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("No se pudo leer %s."), *File);
		return;
	}
	Beat = FMath::Max(Num(Json, TEXT("compas"), 180.0 / 168.0), 0.01);
	Sky = Str(Json, TEXT("cielo"));
	const bool bParis = Sky.IsEmpty();
	if (bParis)
	{
		Bulb = Light(Hex(TEXT("ffc36b")), 2.2f);
		Bulb2 = Light(Hex(TEXT("ff9d2e")), 1.9f);
	}
	else Steady = Light(Hex(TEXT("ffc261")), 1.7f);

	// luces de las mallas que ya puso el nivel
	TArray<UStaticMeshComponent*> LevelParts;
	Level.GetComponents(LevelParts);
	for (UStaticMeshComponent* Part : LevelParts) LightSlots(*Part);

	// discos
	for (const ARCLevelActor::FMoverPart& Item : Level.GetMoverParts())
	{
		if (Level.SimWorld.Movers[Item.Mover].Kind != rc::EMover::Sink) continue;
		FRCSinkDisc Disc;
		Disc.Mover = Item.Mover;
		Disc.Part = Item.Part;
		Disc.Base = Item.Base;
		Disc.bFold = bParis;
		Disc.Edge = Light(Hex(TEXT("ffc261")), 1.75f);
		TArray<USceneComponent*> Pieces;
		Item.Part->GetChildrenComponents(true, Pieces);
		for (USceneComponent* Child : Pieces)
		{
			UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Child);
			if (!Mesh || !Disc.Edge) continue;
			const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				const FString Name = Slots[Index].ToString();
				if (Name.Contains(TEXT("M_ciAviso")) || Name.Contains(TEXT("M_ffffff_b8e43"))) Mesh->SetMaterial(Index, Disc.Edge);
			}
		}
		Discs.Add(Disc);
	}

	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// halos: esferas aditivas que se apagan hacia el borde. Los de París ya los pone ARCLevelActor::DressParis
	if (UInstancedStaticMeshComponent* Halos = bParis ? nullptr : AddInstances(Ball, Material(TEXT("M_RC_Halo")), 3))
	{
		for (const FObj& Item : List(Json, TEXT("halos")))
		{
			const FLinearColor Color = Hex(*Str(Item, TEXT("c"))) * static_cast<float>(Num(Item, TEXT("a"), 1));
			const int32 Index = Halos->AddInstance(FTransform(FQuat::Identity, RCConv::Position(Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))), FVector(Num(Item, TEXT("r"), 1))));
			Halos->SetCustomDataValue(Index, 0, Color.R);
			Halos->SetCustomDataValue(Index, 1, Color.G);
			Halos->SetCustomDataValue(Index, 2, Color.B, true);
		}
	}

	if (bParis)
	{
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		UInstancedStaticMeshComponent* Bulbs = AddInstances(Ball, Bulb2, 0);
		if (Bulbs && Json->TryGetArrayField(TEXT("bombillas"), Points) && Points)
		{
			for (const TSharedPtr<FJsonValue>& Value : *Points)
			{
				rc::Vec3 At;
				if (Point(Value->AsArray(), At)) Bulbs->AddInstance(FTransform(FQuat::Identity, RCConv::Position(At), FVector(0.17)));
			}
		}
		// la bombilla que cuelga bajo cada sombrilla
		if (UInstancedStaticMeshComponent* Hanging = AddInstances(Ball, Bulb, 0))
		{
			for (const FRCSinkDisc& Disc : Discs) Hanging->AddInstance(FTransform(FQuat::Identity, RCConv::Position(Disc.Base.X, Disc.Base.Y - 0.9, Disc.Base.Z), FVector(0.26)));
		}

		const FObj* Places = nullptr;
		if (Json->TryGetObjectField(TEXT("lugares"), Places) && Places)
		{
			const auto Spot = [&](const TCHAR* Name)
			{
				rc::Vec3 At;
				const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
				if ((*Places)->TryGetArrayField(Name, Values) && Values) Point(*Values, At);
				return At;
			};
			RecordAt = Spot(TEXT("Paris_Disco"));
			Record = AddMesh(TEXT("SM_Paris_Disco"));
			rc::Pose Box;
			Box.Pos = Spot(TEXT("Paris_Gramofono"));
			Box.Rot = rc::FromEuler({0, 0.4, 0});
			Put(AddMesh(TEXT("SM_Paris_Gramofono")), Box);
			HornAt.Pos = Spot(TEXT("Paris_Bocina"));
			HornAt.Rot = rc::Mul(Box.Rot, rc::FromEuler({1.05, 0, 0}));
			Horn = AddMesh(TEXT("SM_Paris_Bocina"));
		}
		for (int32 Index = 0; Index < rc::NoteCount; ++Index)
		{
			UStaticMeshComponent* Part = AddMesh(TEXT("SM_Paris_Nota"));
			if (!Part) break;
			Part->SetCastShadow(false);
			Notes.Add(Part);
		}
		UMaterialInterface* Haze = Material(TEXT("M_RC_Bruma"));
		UStaticMesh* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
		int32 Order = 0;
		for (const FObj& Item : List(Json, TEXT("bruma")))
		{
			UMaterialInstanceDynamic* Layer = Haze ? UMaterialInstanceDynamic::Create(Haze, this) : nullptr;
			UStaticMeshComponent* Part = Layer ? AddShape(Plane, Layer) : nullptr;
			if (!Part) break;
			Layer->SetScalarParameterValue(TEXT("Alfa"), static_cast<float>(Num(Item, TEXT("alfa"), 0.8)));
			Layer->SetScalarParameterValue(TEXT("Escala"), static_cast<float>(Num(Item, TEXT("escala"), 0.015)));
			Part->SetCastShadow(false);
			Part->SetTranslucentSortPriority(Order++); // la de abajo primero
			Part->SetRelativeLocation(RCConv::Position(60, Num(Item, TEXT("y")), -500));
			Part->SetRelativeScale3D(FVector(3000, 3400, 1));
		}
		return;
	}

	for (const FObj& Item : List(Json, TEXT("telas")))
	{
		const int32 First = static_cast<int32>(Num(Item, TEXT("primera"))), Count = static_cast<int32>(Num(Item, TEXT("n")));
		for (int32 Index = 1; Index < Count; ++Index)
		{
			FCloth Cloth;
			Cloth.Part = AddMesh(Str(Item, TEXT("mesh")));
			if (!Cloth.Part) break;
			Cloth.X = Num(Item, TEXT("x"));
			Cloth.Y = Num(Item, TEXT("y"));
			// cada placa tiene un solo choque: de él salen los bordes de la tela
			for (int32 Col = 0; Col < static_cast<int32>(Level.SimWorld.Cols.size()); ++Col)
			{
				if (Level.SimWorld.Cols[Col].Mover == First + Index - 1) Cloth.Back = Col;
				if (Level.SimWorld.Cols[Col].Mover == First + Index) Cloth.Front = Col;
			}
			Cloths.Add(Cloth);
		}
	}
	// en la aurora el latón brilla un poco y esas mallas llevan _A
	const FString Suffix = Sky == TEXT("aurora") ? TEXT("_A") : TEXT("");
	for (const FObj& Item : List(Json, TEXT("acordeones")))
	{
		FGiant Giant;
		Giant.Where = Where(Item);
		Giant.Parts.Add(AddMesh(TEXT("SM_Cielo_Acordeon_Botones") + Suffix));
		Giant.Parts.Add(AddMesh(TEXT("SM_Cielo_Acordeon_Teclas") + Suffix));
		for (int32 Index = 0; Index < rc::AccordionRibs; ++Index)
		{
			Giant.Parts.Add(AddMesh(Index % 2 ? FString(TEXT("SM_Cielo_Acordeon_Tela")) : TEXT("SM_Cielo_Acordeon_Costilla") + Suffix));
		}
		Accordions.Add(Giant);
	}
	for (const FObj& Item : List(Json, TEXT("metronomos")))
	{
		FGiant Giant;
		Giant.Where = Where(Item);
		Giant.Parts.Add(AddMesh(TEXT("SM_Cielo_Metronomo") + Suffix));
		Giant.Parts.Add(AddMesh(TEXT("SM_Cielo_Aguja") + Suffix));
		Metronomes.Add(Giant);
	}

	if (UMaterialInterface* Paint = Material(TEXT("M_RC_Cielo_") + Sky))
	{
		Dome = AddShape(Ball, Paint);
		if (Dome)
		{
			Dome->SetRelativeScale3D(FVector(1800)); // 900 m de radio
			Dome->SetCastShadow(false);
			Dome->bAffectDynamicIndirectLighting = false;
			Dome->bAffectDistanceFieldLighting = false;
			Dome->bVisibleInRayTracing = false;
		}
	}
	if (UMaterialInterface* Paint = Material(TEXT("M_RC_Nubes_") + Sky))
	{
		Sea = AddMesh(TEXT("SM_Cielo_Nubes"), Paint);
		if (Sea)
		{
			Sea->SetCastShadow(false);
			Sea->SetBoundsScale(1.2f); // el material sube las olas hasta unos 15 m
		}
	}
}

// ---------- cada cuadro ----------
void ARCVals::Sounds(double Time, const FVector& Camera)
{
	const double Before = HeardAt;
	HeardAt = Time;
	URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>();
	if (!Audio || Before < 0 || Time <= Before || Time - Before > 0.5) return; // recién cargado, en pausa o vuelto a empezar

	const rc::World& World = LevelActor->SimWorld;
	float Near[4] = {}; // la más cercana de cada clase: pliega, abre, tecla o botón, fuelle
	for (const rc::Collider& Box : World.Cols)
	{
		if (Box.Mover < 0) continue;
		const rc::Mover& M = World.Movers[Box.Mover];
		int32 Kind = -1;
		if (M.Kind == rc::EMover::Sink)
		{
			const bool bParasol = Sky.IsEmpty();
			const double Was = rc::Sunk(M, Before), Now = rc::Sunk(M, Time);
			if (Was <= 0 && Now > 0) Kind = bParasol ? 0 : 2;
			else if (bParasol && Was >= 1 && Now < 1) Kind = 1;
		}
		else if (M.Kind == rc::EMover::Bellows && rc::Opened(M, Before) <= 0 && rc::Opened(M, Time) > 0) Kind = 3;
		if (Kind < 0) continue;
		const FVector At = Box.Shape == rc::EShape::Box ? RCConv::Position((Box.X0 + Box.X1) / 2, Box.Y0, (Box.Z0 + Box.Z1) / 2) : RCConv::Position(Box.CX, Box.CY, Box.CZ);
		Near[Kind] = FMath::Max(Near[Kind], static_cast<float>(FMath::Clamp((2500 - FVector::Dist(At, Camera)) / 2100, 0.0, 1.0)));
	}
	const ERCSound Names[4] = {ERCSound::Fold, ERCSound::Unfold, ERCSound::Key, ERCSound::Bellows};
	for (int32 Kind = 0; Kind < 4; ++Kind)
	{
		if (Near[Kind] > 0) Audio->Play(Names[Kind], Near[Kind]);
	}
}

void ARCVals::Update(double Time, const FVector& Camera, bool bSounds)
{
	using namespace RCValsFile;
	if (!LevelActor) return;
	const rc::World& World = LevelActor->SimWorld;
	for (FRCSinkDisc& Disc : Discs) Disc.Update(World.Movers[Disc.Mover], Time);
	if (bSounds) Sounds(Time, Camera);

	const double Beating = rc::Pulse(Time, Beat);
	if (Bulb) Bulb->SetScalarParameterValue(StrengthName, static_cast<float>(1.8 + 0.7 * Beating));
	if (Bulb2) Bulb2->SetScalarParameterValue(StrengthName, static_cast<float>(1.7 + 0.7 * Beating));
	for (int32 Index = 0; Index < Windows.Num(); ++Index)
	{
		Windows[Index]->SetScalarParameterValue(WindowName, static_cast<float>(WindowBase[Index] * (0.85 + 0.4 * Beating)));
	}
	if (Record)
	{
		rc::Pose Pose;
		Pose.Pos = RecordAt;
		Pose.Rot = rc::FromEuler({0, -Time * 2 * UE_DOUBLE_PI / (4 * Beat), 0}); // una vuelta cada cuatro compases
		Put(Record, Pose);
	}
	if (Horn)
	{
		rc::Pose Pose = HornAt;
		Pose.Scale = {1 + 0.05 * Beating, 1 + 0.03 * Beating, 1 + 0.05 * Beating};
		Put(Horn, Pose);
	}
	for (int32 Index = 0; Index < Notes.Num(); ++Index) Put(Notes[Index], rc::Note(Index, Time, Beat));
	for (const FCloth& Cloth : Cloths) Put(Cloth.Part, rc::Cloth(Cloth.X, Cloth.Y, World.Cols[Cloth.Back].Z0, World.Cols[Cloth.Front].Z1));
	const auto Move = [](const FGiant& Giant, const std::vector<rc::Pose>& Poses)
	{
		for (int32 Index = 0; Index < Giant.Parts.Num(); ++Index) Put(Giant.Parts[Index], Poses[Index]);
	};
	for (const FGiant& Giant : Accordions) Move(Giant, rc::Accordion(Giant.Where, Time, Beat));
	for (const FGiant& Giant : Metronomes) Move(Giant, rc::Metronome(Giant.Where, Time, Beat));

	// el cielo y el mar de nubes acompañan a la cámara
	if (Dome) Dome->SetWorldLocation(Camera);
	if (Sea) Sea->SetWorldLocation(FVector(Camera.X, Camera.Y, -1300));
}
