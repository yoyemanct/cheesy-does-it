#include "RCGame/RCValsActor.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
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
	WindowBeat.Reset();
	Paints.Reset();
	ArchPaints.Reset();
	Strings.Reset();
	ArchGlows.Reset();
	Beats.Reset();
	Plate = Horse = nullptr;
	Pieces.Reset();
	Dancers.Reset();
	Hands[0] = Hands[1] = nullptr;
	Dust = nullptr;
	Key = nullptr;
	DialLight = nullptr;
	Moon = nullptr;
	Route.clear();
	Progress = Chime = 0;
	bKeySet = bRunnerDone = false;
	StrumAt = -1;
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
		for (const auto& Paint : Paints)
		{
			if (Paint.Value && Name.Contains(Paint.Key)) Part.SetMaterial(Index, Paint.Value);
		}
		if (Name.Contains(TEXT("M_ciLuz")) && Steady) Part.SetMaterial(Index, Steady);
		else if (Name.Contains(TEXT("M_tjBulb2")) && Bulb2) Part.SetMaterial(Index, Bulb2);
		else if (Name.Contains(TEXT("M_tjBulb")) && Bulb) Part.SetMaterial(Index, Bulb);
		else if (Name.Contains(TEXT("M_tjFac")) || Name.Contains(TEXT("M_mdTapa")))
		{
			// fachadas de París y tapa de la guitarra: solo late la fuerza de la ventana, el dibujo sigue siendo el importado
			UMaterialInstanceDynamic* Window = Part.CreateDynamicMaterialInstance(Index);
			float Base = 0;
			if (!Window) continue;
			if (Window->GetScalarParameterValue(FHashedMaterialParameterInfo(RCValsFile::WindowName), Base) && Base > 0)
			{
				Windows.Add(Window);
				WindowBeat.Add(Name.Contains(TEXT("M_mdTapa")) ? FVector2f(0.867f, 0.467f) * Base : FVector2f(0.85f, 0.4f) * Base);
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
	const bool bParis = Sky.IsEmpty(), bPlaza = Sky == TEXT("plaza"), bWorkshop = Sky == TEXT("taller");
	if (bParis)
	{
		Bulb = Light(Hex(TEXT("ffc36b")), 2.2f);
		Bulb2 = Light(Hex(TEXT("ff9d2e")), 1.9f);
	}
	else if (bPlaza) PaintPlaza();
	else if (bWorkshop) PaintWorkshop();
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
		TArray<USceneComponent*> Inside;
		Item.Part->GetChildrenComponents(true, Inside);
		for (USceneComponent* Child : Inside)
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
	AddPieces(Json);
	if (bPlaza || bWorkshop)
	{
		if (bPlaza) DressPlaza(Json);
		else DressWorkshop(Json);
		return;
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

// ---------- Plaza Mayor ----------
UMaterialInstanceDynamic* ARCVals::Glossy(const TCHAR* Color, const TCHAR* Glow, float Roughness)
{
	using namespace RCValsFile;
	UMaterialInterface* Base = Material(TEXT("M_RC_Brillo"));
	UMaterialInstanceDynamic* Made = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
	if (!Made) return nullptr;
	Made->SetVectorParameterValue(ColorName, Hex(Color));
	Made->SetVectorParameterValue(TEXT("Emision"), Hex(Glow));
	Made->SetScalarParameterValue(TEXT("Aspereza"), Roughness);
	return Made;
}

void ARCVals::PaintPlaza()
{
	using namespace RCValsFile;
	const auto Add = [this](const TCHAR* Slot, UMaterialInstanceDynamic* Paint, float Rest, float Gain)
	{
		Paints.Add(Slot, Paint);
		if (Paint) Beats.Add(FBeat{Paint, Rest, Gain});
	};
	Add(TEXT("M_mdV1"), Glossy(TEXT("4a2410"), TEXT("ffab4a"), 0.6f), 0.72f, 0.25f);
	Add(TEXT("M_mdV2"), Glossy(TEXT("4a2410"), TEXT("ff8a3a"), 0.6f), 0.42f, 0.2f);
	Add(TEXT("M_mdArcoOn"), Glossy(TEXT("ffb52e"), TEXT("ff8a10"), 0.4f), 1.f, 0.7f);
	Add(TEXT("M_mdFarol"), Light(Hex(TEXT("ffb861")), 1.1f), 1.1f, 0.4f);
	Add(TEXT("M_mdCaja"), Light(Hex(TEXT("ffc261")), 1.f), 1.f, 0.7f);
	// estos dos no siguen el pulso común: los mueve UpdatePlaza
	Paints.Add(TEXT("M_mdBoca"), Light(Hex(TEXT("ff8a2e")), 0.75f));
	for (int32 Group = 0; Group < 3; ++Group) Paints.Add(FString::Printf(TEXT("M_mdBombilla%d"), Group), Light(Hex(TEXT("ffbe62")), 0.6f));
}

void ARCVals::DressPlaza(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	const FObj* Item = nullptr;
	rc::Pose Body;
	if (Json->TryGetObjectField(TEXT("guitarra"), Item) && Item)
	{
		Guitar = {Num(*Item, TEXT("x")), Num(*Item, TEXT("y")), Num(*Item, TEXT("z"))};
		Body.Pos = Guitar;
		Body.Rot = rc::FromEuler({Num(*Item, TEXT("inc")), 0, 0});
	}
	const FVector Up = RCConv::Position(rc::Rotate(Body.Rot, {0, 1, 0})).GetSafeNormal();
	for (const FObj& Line : List(Json, TEXT("cuerdas")))
	{
		UMaterialInterface* Base = Material(TEXT("M_RC_Cuerda"));
		FStringPart String;
		String.Paint = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
		String.Part = AddMesh(TEXT("SM_Madrid_Cuerda"), String.Paint);
		if (!String.Part || !String.Paint) break;
		const double Thick = Num(Line, TEXT("r"), 0.034) / 0.034; // la malla tiene el grueso de la primera
		Put(String.Part, rc::Attach(Body, {Num(Line, TEXT("x")), Num(Line, TEXT("y")), Num(Line, TEXT("z"))}, {}, {1, Thick, Thick}));
		String.Paint->SetVectorParameterValue(TEXT("Arriba"), FLinearColor(static_cast<float>(Up.X), static_cast<float>(Up.Y), static_cast<float>(Up.Z)));
		String.Part->SetCastShadow(false);
		String.Part->SetBoundsScale(1.1f); // el material la mueve hasta 13 cm
		Strings.Add(String);
	}
	if (Json->TryGetObjectField(TEXT("caja"), Item) && Item) MusicBox = {Num(*Item, TEXT("x")), Num(*Item, TEXT("y")), Num(*Item, TEXT("z"))};
	Plate = AddMesh(TEXT("SM_Madrid_Plato"));
	Horse = AddMesh(TEXT("SM_Madrid_Caballo"));

	const TCHAR* const NoteColors[] = {TEXT("ffd27a"), TEXT("ff9d7a"), TEXT("9fe0ff")};
	for (const TCHAR* Color : NoteColors) ArchPaints.Add(Light(Hex(Color), 1.35f));
	for (int32 Index = 0; Index < rc::PlazaNotes; ++Index)
	{
		UStaticMeshComponent* Part = AddMesh(TEXT("SM_Madrid_Nota"), ArchPaints[Index % 3]);
		if (!Part) break;
		Part->SetCastShadow(false);
		Notes.Add(Part);
	}

	// luz de los arcos encendidos: haz, aro y brasa sobre la tarima
	UMaterialInterface* Beam = Material(TEXT("M_RC_Haz"));
	UMaterialInstanceDynamic* BeamPaint = Beam ? UMaterialInstanceDynamic::Create(Beam, this) : nullptr;
	UMaterialInstanceDynamic* RingPaint = Light(Hex(TEXT("ffb43a")), 1.f);
	ArchPaints.Add(BeamPaint);
	ArchPaints.Add(RingPaint);
	if (BeamPaint) Beats.Add(FBeat{BeamPaint, 0.9f, 0.45f});
	if (RingPaint) Beats.Add(FBeat{RingPaint, 1.f, 0.8f});
	UMaterialInterface* Ember = Material(TEXT("M_RC_Brasa"));
	for (const rc::Arch& Arch : LevelActor->Arches)
	{
		FArchGlow Glow;
		const double Ring = Arch.R + 0.02, Disc = Arch.R * 0.96;
		rc::Pose At[3];
		At[0].Pos = {Arch.X, Arch.Y, Arch.Z};
		At[1].Pos = {Arch.X, Arch.Y - 0.03, Arch.Z};
		At[1].Scale = {Ring, 1.5, Ring};
		At[2].Pos = {Arch.X, Arch.Y + 0.012, Arch.Z};
		At[2].Scale = {Disc, 1, Disc};
		Glow.Parts[0] = BeamPaint ? AddMesh(TEXT("SM_Madrid_Haz"), BeamPaint) : nullptr;
		Glow.Parts[1] = RingPaint ? AddMesh(TEXT("SM_Madrid_Aro"), RingPaint) : nullptr;
		Glow.Parts[2] = Ember ? AddMesh(TEXT("SM_Madrid_Brasa"), Ember) : nullptr;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			if (!Glow.Parts[Index]) continue;
			Put(Glow.Parts[Index], At[Index]);
			Glow.Parts[Index]->SetCastShadow(false);
			Glow.Parts[Index]->SetVisibility(false);
		}
		ArchGlows.Add(Glow);
	}
	StrumSeen = LevelActor->ArchStrums();
}

void ARCVals::UpdatePlaza(double Time, double Beating)
{
	using namespace RCValsFile;
	if (StrumSeen != LevelActor->ArchStrums())
	{
		StrumSeen = LevelActor->ArchStrums();
		StrumAt = Time;
	}
	const double Strummed = StrumAt < 0 ? 0 : rc::Strum(Time - StrumAt);
	const FLinearColor Quiet = Hex(TEXT("e8c48c")), Loud = Hex(TEXT("fff3cf")) * 1.7f;
	for (int32 Index = 0; Index < Strings.Num(); ++Index)
	{
		const double Swing = rc::StringSwing(Index, Time, Beat, Strummed);
		Strings[Index].Paint->SetScalarParameterValue(TEXT("Amplitud"), static_cast<float>(rc::StringOffset(Index, Time, Swing) * 100));
		Strings[Index].Paint->SetVectorParameterValue(ColorName, FMath::Lerp(Quiet, Loud, static_cast<float>(FMath::Min(1.0, Swing * 13))));
	}
	const auto Set = [this](const FString& Slot, double Value)
	{
		const TObjectPtr<UMaterialInstanceDynamic>* Paint = Paints.Find(Slot);
		if (Paint && *Paint) (*Paint)->SetScalarParameterValue(StrengthName, static_cast<float>(Value));
	};
	Set(TEXT("M_mdBoca"), 0.75 + 0.45 * Beating + 0.8 * Strummed);
	for (int32 Group = 0; Group < 3; ++Group) Set(FString::Printf(TEXT("M_mdBombilla%d"), Group), rc::BulbGroup(Group, Time, Beat));

	const std::vector<rc::Pose> Turning = rc::Carousel(MusicBox, Time, Beat);
	Put(Plate, Turning[0]);
	Put(Horse, Turning[1]);
	for (int32 Index = 0; Index < Notes.Num(); ++Index) Put(Notes[Index], rc::PlazaNote(Index, Guitar, Time, Beat));
	for (int32 Index = 0; Index < ArchGlows.Num(); ++Index)
	{
		for (UStaticMeshComponent* Part : ArchGlows[Index].Parts)
		{
			if (Part) Part->SetVisibility(LevelActor->IsArchLit(Index));
		}
	}
}

// ---------- piezas sueltas ----------
void ARCVals::AddPieces(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	for (const FObj& Item : List(Json, TEXT("piezas")))
	{
		FPiece Piece;
		Piece.Part = AddMesh(Str(Item, TEXT("mesh")));
		if (!Piece.Part) continue;
		const FString Kind = Str(Item, TEXT("mov"));
		Piece.What.Kind = Kind == TEXT("vaiven") ? rc::EPiece::Swing : Kind == TEXT("escape") ? rc::EPiece::Escape : Kind == TEXT("campana") ? rc::EPiece::Bell : rc::EPiece::Turn;
		Piece.What.A = Num(Item, TEXT("a"));
		Piece.What.W = Num(Item, TEXT("w"));
		Piece.What.Phase = Num(Item, TEXT("fase"));
		const double S = Num(Item, TEXT("s"), 1);
		Piece.What.Base.Pos = {Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))};
		Piece.What.Base.Scale = {S, S, S};
		const TArray<TSharedPtr<FJsonValue>>* Turn = nullptr;
		rc::Vec3 Euler;
		if (Item->TryGetArrayField(TEXT("r"), Turn) && Turn && Point(*Turn, Euler)) Piece.What.Base.Rot = rc::FromEuler(Euler);
		Pieces.Add(Piece);
	}
}

// ---------- taller del relojero ----------
template <class T> T* ARCVals::AddLight(const TCHAR* Color, float Intensity)
{
	T* Made = NewObject<T>(this);
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetupAttachment(Root);
	Made->SetLightColor(RCValsFile::Hex(Color));
	Made->SetIntensity(Intensity);
	Made->SetCastShadows(false);
	AddInstanceComponent(Made);
	Made->RegisterComponent();
	return Made;
}

void ARCVals::PaintWorkshop()
{
	using namespace RCValsFile;
	UMaterialInstanceDynamic* Edge = Light(Hex(TEXT("ffb950")), 1.25f);
	Paints.Add(TEXT("M_rlBorde"), Edge);
	if (Edge) Beats.Add(FBeat{Edge, 1.25f, 0.75f});
	// luces pintadas, sombras, vidrio y dibujos con luz propia. UpdateWorkshop cambia la fuerza de la esfera y de su halo
	const TCHAR* const Slots[] = {TEXT("Halo"), TEXT("Pool"), TEXT("MoonP"), TEXT("Beam"), TEXT("Cone"), TEXT("Blob"), TEXT("Glass"), TEXT("Lens"), TEXT("Opal"), TEXT("Glow"), TEXT("Night")};
	for (const TCHAR* Slot : Slots)
	{
		UMaterialInterface* Base = Material(FString(TEXT("M_RC_Taller_")) + Slot);
		if (Base) Paints.Add(FString(TEXT("M_rl")) + Slot, UMaterialInstanceDynamic::Create(Base, this));
	}
}

void ARCVals::DressWorkshop(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	// el cuarto no tapa la luz de la cúpula ni entra en Lumen: en el prototipo el relleno atraviesa los muros
	if (UStaticMeshComponent* Room = AddMesh(TEXT("SM_Taller_Cuarto")))
	{
		Room->SetCastShadow(false);
		Room->bAffectDynamicIndirectLighting = false;
		Room->bAffectDistanceFieldLighting = false;
		Room->bVisibleInRayTracing = false;
		Room->MarkRenderStateDirty();
	}
	const TCHAR* const Soft[] = {TEXT("SM_Taller_Luces"), TEXT("SM_Taller_Sombras"), TEXT("SM_Taller_Vidrio")};
	for (const TCHAR* Name : Soft)
	{
		UStaticMeshComponent* Part = AddMesh(Name);
		if (!Part) continue;
		Part->SetCastShadow(false);
		bool bPainted = true;
		for (int32 Index = 0; Index < Part->GetNumMaterials(); ++Index) bPainted = bPainted && Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Index));
		if (!bPainted) Part->SetVisibility(false); // sin su material transparente taparía el nivel
	}

	const FObj* Item = nullptr;
	if (Json->TryGetObjectField(TEXT("agujas"), Item) && Item)
	{
		const TCHAR* const Names[] = {TEXT("SM_Taller_Minutero"), TEXT("SM_Taller_Horario")};
		const TCHAR* const Depth[] = {TEXT("minutero"), TEXT("horario")};
		for (int32 Index = 0; Index < 2; ++Index)
		{
			Hands[Index] = AddMesh(Names[Index]);
			HandsAt[Index] = {Num(*Item, TEXT("x")), Num(*Item, TEXT("y")), Num(*Item, Depth[Index])};
		}
	}
	if (Json->TryGetObjectField(TEXT("parejas"), Item) && Item)
	{
		Stage = Where(*Item);
		StageA = Num(*Item, TEXT("a"));
		StageB = Num(*Item, TEXT("b"));
		StageLap = FMath::Max(Num(*Item, TEXT("vuelta"), 20), 0.01);
		const int32 Count = static_cast<int32>(Num(*Item, TEXT("n")));
		for (int32 Index = 0; Index < Count; ++Index)
		{
			UStaticMeshComponent* Part = AddMesh(FString::Printf(TEXT("SM_Taller_Pareja_%d"), Index + 1));
			if (!Part) break;
			Part->SetCastShadow(false);
			Dancers.Add(Part);
		}
	}
	const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
	if (Json->TryGetArrayField(TEXT("ruta"), Points) && Points)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Points)
		{
			const TArray<TSharedPtr<FJsonValue>>& Pair = Value->AsArray();
			rc::Vec3 At;
			if (Pair.Num() == 2 && Pair[0]->TryGetNumber(At.X) && Pair[1]->TryGetNumber(At.Z)) Route.push_back(At);
		}
	}
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Dust = AddInstances(Ball, Material(TEXT("M_RC_Halo")), 3);
	if (Dust && Json->TryGetArrayField(TEXT("polvo"), Points) && Points)
	{
		const FLinearColor Color = Hex(TEXT("ffdca0")) * 0.75f;
		for (const TSharedPtr<FJsonValue>& Value : *Points)
		{
			rc::Vec3 At;
			if (!Point(Value->AsArray(), At)) continue;
			const int32 Index = Dust->AddInstance(FTransform(FQuat::Identity, RCConv::Position(At), FVector(0.09)));
			Dust->SetCustomDataValue(Index, 0, Color.R);
			Dust->SetCustomDataValue(Index, 1, Color.G);
			Dust->SetCustomDataValue(Index, 2, Color.B, true);
		}
	}
	LightWorkshop();
}

void ARCVals::LightWorkshop()
{
	Moon = AddLight<UDirectionalLightComponent>(TEXT("7fa6ff"), 1.1f);
	Moon->SetAtmosphereSunLight(false);
	Moon->SetWorldRotation((-RCConv::Position(-34, 40, -90)).Rotation());
	// La principal alumbra como un sol, pero solo alrededor del jugador: a 42 m, E lux son E·42² candelas
	Key = AddLight<USpotLightComponent>(TEXT("ffcf8e"), 1.f);
	Key->SetIntensityUnits(ELightUnits::Candelas);
	Key->SetAttenuationRadius(12000.f);
	Key->SetInnerConeAngle(0.f);
	Key->SetOuterConeAngle(35.5f);
	Key->SetCastShadows(true);
	// en el prototipo estas dos caen con la distancia algo más despacio que en la realidad: se compensa a la distancia del camino
	UPointLightComponent* Lamp = AddLight<UPointLightComponent>(TEXT("ffb765"), 1.f);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(1050.f);
	Lamp->SetAttenuationRadius(6000.f);
	Lamp->SetRelativeLocation(RCConv::Position(-25, 8.5, -63));
	DialLight = AddLight<UPointLightComponent>(TEXT("ffb04a"), 1.f);
	DialLight->SetIntensityUnits(ELightUnits::Candelas);
	DialLight->SetAttenuationRadius(7500.f);
	DialLight->SetRelativeLocation(RCConv::Position(34, 13, -129));
}

void ARCVals::Follow(const rc::Sim& Runner, double Dt)
{
	bRunnerDone = Runner.bDone;
	if (Route.size() < 2) return;
	const double Forward = -Runner.Z, Goal = Runner.bDone ? 1.0 : FMath::Min(0.985, rc::RouteProgress(Route, Runner.X, Forward));
	Progress += (Goal - Progress) * (1 - FMath::Exp(-3 * Dt));
	Chime += ((Runner.bDone ? 1.0 : 0.0) - Chime) * (1 - FMath::Exp(-(Runner.bDone ? 5.0 : 2.0) * Dt));
	// la luz gira con calma detrás del jugador; si reaparece lejos, salta con él
	const bool bFar = !bKeySet || FMath::Square(Runner.X - KeyAt.X) + FMath::Square(Runner.Z - KeyAt.Z) > 900;
	KeyYaw = bFar ? Runner.Yaw : KeyYaw + FMath::Atan2(FMath::Sin(Runner.Yaw - KeyYaw), FMath::Cos(Runner.Yaw - KeyYaw)) * (1 - FMath::Exp(-1.6 * Dt));
	KeyAt = {Runner.X, Runner.Y, Runner.Z};
	bKeySet = true;
}

void ARCVals::UpdateWorkshop(double Time, double Beating)
{
	using namespace RCValsFile;
	for (int32 Index = 0; Index < Dancers.Num(); ++Index) Put(Dancers[Index], rc::Dancer(Index, Dancers.Num(), Stage, StageA, StageB, StageLap, Time, Beat));
	for (int32 Index = 0; Index < 2; ++Index)
	{
		rc::Pose Pose;
		Pose.Pos = HandsAt[Index];
		Pose.Rot = rc::FromEuler({0, 0, Index == 0 ? rc::MinuteHand(Progress) : rc::HourHand(Progress)});
		Put(Hands[Index], Pose);
	}
	if (Dust) Dust->SetRelativeLocation(RCConv::Position(FMath::Sin(Time * 0.13) * 1.5, FMath::Sin(Time * 0.17) * 0.8, FMath::Cos(Time * 0.11) * 1.5));

	// la esfera se aviva según se llega a medianoche
	const double Glow = (1 + Progress * 0.12 + Chime * (0.45 + 0.2 * FMath::Sin(Time * 7))) * (1 + 0.13 * Beating);
	const auto Set = [this](const FString& Slot, double Value)
	{
		const TObjectPtr<UMaterialInstanceDynamic>* Paint = Paints.Find(Slot);
		if (Paint && *Paint) (*Paint)->SetScalarParameterValue(StrengthName, static_cast<float>(Value));
	};
	Set(TEXT("M_rlOpal"), Glow);
	Set(TEXT("M_rlGlow"), Glow * 1.12);
	Set(TEXT("M_rlHalo"), 0.5 + Progress * 0.15 + Chime * 0.4);
	if (DialLight) DialLight->SetIntensity(static_cast<float>(1470 * (1 + 1.19 * Chime) * (0.6 + 0.4 * Progress)));
	if (Moon) Moon->SetIntensity(static_cast<float>(1.5 * FMath::Lerp(0.75, 1.1, FMath::SmoothStep(0.2, 0.45, Progress))));
	if (Key && bKeySet)
	{
		const FVector Target = RCConv::Position(KeyAt.X + FMath::Sin(KeyYaw) * 9, KeyAt.Y - 1, KeyAt.Z - FMath::Cos(KeyYaw) * 9);
		const FVector From = Target + RCConv::Position(0.5, 0.82, 0.46).GetSafeNormal() * 4200.0;
		Key->SetWorldLocationAndRotation(From, (Target - From).Rotation());
		const FLinearColor Start = Hex(TEXT("ffcf8e")), Middle = Hex(TEXT("ffe2bd")), Last = Hex(TEXT("ffc987"));
		const FLinearColor Half = FMath::Lerp(Start, Middle, static_cast<float>(FMath::SmoothStep(0.22, 0.4, Progress)));
		Key->SetLightColor(FMath::Lerp(Half, Last, static_cast<float>(FMath::SmoothStep(0.6, 0.85, Progress))));
		Key->SetIntensity(static_cast<float>(FMath::Lerp(4.4, 3.6, FMath::SmoothStep(0.6, 0.9, Progress)) * 42 * 42));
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
		Windows[Index]->SetScalarParameterValue(WindowName, static_cast<float>(WindowBeat[Index].X + WindowBeat[Index].Y * Beating));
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
	if (Sky.IsEmpty()) for (int32 Index = 0; Index < Notes.Num(); ++Index) Put(Notes[Index], rc::Note(Index, Time, Beat));
	for (const FCloth& Cloth : Cloths) Put(Cloth.Part, rc::Cloth(Cloth.X, Cloth.Y, World.Cols[Cloth.Back].Z0, World.Cols[Cloth.Front].Z1));
	const auto Move = [](const FGiant& Giant, const std::vector<rc::Pose>& Poses)
	{
		for (int32 Index = 0; Index < Giant.Parts.Num(); ++Index) Put(Giant.Parts[Index], Poses[Index]);
	};
	for (const FGiant& Giant : Accordions) Move(Giant, rc::Accordion(Giant.Where, Time, Beat));
	for (const FGiant& Giant : Metronomes) Move(Giant, rc::Metronome(Giant.Where, Time, Beat));

	for (const FBeat& Item : Beats) Item.Paint->SetScalarParameterValue(StrengthName, static_cast<float>(Item.Rest + Item.Gain * Beating));
	for (const FPiece& Item : Pieces) Put(Item.Part, rc::PieceAt(Item.What, Time, bRunnerDone));
	if (Strings.Num() > 0) UpdatePlaza(Time, Beating);
	if (Route.size() > 1) UpdateWorkshop(Time, Beating);

	// el cielo y el mar de nubes acompañan a la cámara
	if (Dome) Dome->SetWorldLocation(Camera);
	if (Sea) Sea->SetWorldLocation(FVector(Camera.X, Camera.Y, -1300));
}
