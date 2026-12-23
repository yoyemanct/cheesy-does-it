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
#include "RCGame/RCEnvironment.h"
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

	constexpr int32 HarborPuffs = 8; // bocanadas por chimenea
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
	WarnEdges.Reset();
	Awnings.Reset();
	Riders.Reset();
	CableWheels.Reset();
	Birds.Reset();
	Boats.Reset();
	Chimneys.Reset();
	Smoke = Flash = nullptr;
	Beam = Cat = FarCars[0] = FarCars[1] = nullptr;
	Flag = nullptr;
	Reeds.Reset();
	TrayEdges.Reset();
	Fishes.Reset();
	Pennants.Reset();
	Petals.Reset();
	PetalParts = nullptr;
	CatWaving = CatArm[0] = CatArm[1] = CatArm[2] = nullptr;
	CatMover = -1;
	LampEdges.Reset();
	KitchenEdges.Reset();
	Needle = nullptr;
	DragonBack = DragonScales = nullptr;
	DragonFin[0] = DragonFin[1] = DragonLights = SkyLampParts = nullptr;
	DragonParts[0] = DragonParts[1] = DragonParts[2] = DragonParts[3] = DragonPearl = nullptr;
	SkyLamps.clear();
	Route.clear();
	Progress = Chime = 0;
	bKeySet = bRunnerDone = false;
	StrumAt = -1;
	Steady = Bulb = Bulb2 = nullptr;
	Record = Horn = Dome = Sea = nullptr;
	Sky.Reset();
	HeardAt = -1;
	Lessons.Reset();
	Candles.clear();
	Cues.Reset();
	CandleGlow = nullptr;
	Boat = BoatFlame = nullptr;
	if (URCAudioSubsystem* Audio = GetGameInstance() ? GetGameInstance()->GetSubsystem<URCAudioSubsystem>() : nullptr)
	{
		Audio->SetAmbient(FString(), 0.f, 0);
		Audio->SetAmbient(FString(), 0.f, 1);
	}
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
		else if ((Name.Contains(TEXT("M_tjFac")) && Sky != TEXT("puerto")) || Name.Contains(TEXT("M_puFac")) || Name.Contains(TEXT("M_jpPapel")) || Name.Contains(TEXT("M_chFarol")) || Name.Contains(TEXT("M_chEsc")) || Name.Contains(TEXT("M_koTela")) || Name.Contains(TEXT("M_koDial")) || Name.Contains(TEXT("M_mdTapa")))
		{
			// fachadas de París y del puerto, papel de los faroles de Japón, faroles y cuello del dragón de China, parlante y dial de la cocina y tapa de la guitarra: solo late la fuerza de la ventana, el dibujo sigue siendo el importado
			UMaterialInstanceDynamic* Window = Part.CreateDynamicMaterialInstance(Index);
			float Base = 0;
			if (!Window) continue;
			if (Window->GetScalarParameterValue(FHashedMaterialParameterInfo(RCValsFile::WindowName), Base) && Base > 0)
			{
				Windows.Add(Window);
				if (Name.Contains(TEXT("M_chFarol"))) WindowBeat.Add(FVector2f(1.143f, 0.857f) * Base);
				else if (Name.Contains(TEXT("M_chEsc"))) WindowBeat.Add(FVector2f(0.764f, 0.545f) * Base);
				else if (Name.Contains(TEXT("M_koTela"))) WindowBeat.Add(FVector2f(0.714f, 1.429f) * Base);
				else if (Name.Contains(TEXT("M_koDial"))) WindowBeat.Add(FVector2f(1.05f, 0.35f) * Base);
				else WindowBeat.Add(Name.Contains(TEXT("M_mdTapa")) ? FVector2f(0.867f, 0.467f) * Base : FVector2f(0.85f, Name.Contains(TEXT("M_puFac")) ? 0.25f : Name.Contains(TEXT("M_jpPapel")) ? 0.45f : 0.4f) * Base);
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
	const bool bParis = Sky.IsEmpty(), bPlaza = Sky == TEXT("plaza"), bWorkshop = Sky == TEXT("taller"), bCave = Sky == TEXT("cueva"), bHarbor = Sky == TEXT("puerto"), bJapan = Sky == TEXT("japon"), bChina = Sky == TEXT("china"), bKitchen = Sky == TEXT("abuela");
	ReadCues(Json);
	if (bParis)
	{
		Bulb = Light(Hex(TEXT("ffc36b")), 2.2f);
		Bulb2 = Light(Hex(TEXT("ff9d2e")), 1.9f);
	}
	else if (bPlaza) PaintPlaza();
	else if (bWorkshop) PaintWorkshop();
	else if (bCave) PaintCave();
	else if (bHarbor) PaintHarbor();
	else if (bJapan) PaintJapan();
	else if (bChina) PaintChina();
	else if (bKitchen) PaintKitchen();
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
	if (!bParis) AddHalos(Json);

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
			Dome->SetRelativeScale3D(FVector(bHarbor ? 6000 : 1800)); // 900 m de radio; en el puerto, 3 km, detrás de los cerros
			Dome->SetCastShadow(false);
			Dome->bAffectDynamicIndirectLighting = false;
			Dome->bAffectDistanceFieldLighting = false;
			Dome->bVisibleInRayTracing = false;
		}
	}
	AddPieces(Json);
	if (bPlaza || bWorkshop || bCave || bHarbor || bJapan || bChina || bKitchen)
	{
		if (bPlaza) DressPlaza(Json);
		else if (bCave) DressCave(Json);
		else if (bHarbor) DressHarbor(Json, Level);
		else if (bJapan) DressJapan(Json, Level);
		else if (bChina) DressChina(Json, Level);
		else if (bKitchen) DressKitchen(Json, Level);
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
	UMaterialInterface* BeamBase = Material(TEXT("M_RC_Haz"));
	UMaterialInstanceDynamic* BeamPaint = BeamBase ? UMaterialInstanceDynamic::Create(BeamBase, this) : nullptr;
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
	UPointLightComponent* Warm = AddLight<UPointLightComponent>(TEXT("ffb765"), 1.f);
	Warm->SetIntensityUnits(ELightUnits::Candelas);
	Warm->SetIntensity(1050.f);
	Warm->SetAttenuationRadius(6000.f);
	Warm->SetRelativeLocation(RCConv::Position(-25, 8.5, -63));
	DialLight = AddLight<UPointLightComponent>(TEXT("ffb04a"), 1.f);
	DialLight->SetIntensityUnits(ELightUnits::Candelas);
	DialLight->SetAttenuationRadius(7500.f);
	DialLight->SetRelativeLocation(RCConv::Position(34, 13, -129));
}

void ARCVals::Follow(const rc::Sim& Runner, double Dt)
{
	bRunnerDone = Runner.bDone;
	if (CandleGlow)
	{
		rc::Vec3 Where;
		const double Power = rc::CandleLight(Candles, {Runner.X, Runner.Y + 1.2, Runner.Z}, Where);
		CandleGlow->SetWorldLocation(RCConv::Position(Where));
		CandleGlow->SetIntensity(static_cast<float>(Power * RCLight::Get(TEXT("cvela"), 1.f)));
	}
	if (LevelActor)
	{
		const std::vector<rc::Collider>& Cols = LevelActor->SimWorld.Cols;
		const int32 Under = Runner.bGround && Runner.On >= 0 && Runner.On < static_cast<int32>(Cols.size()) ? Cols[Runner.On].Mover : -1;
		for (FCue& Cue : Cues)
		{
			if (Cue.Step.Last < Cue.Step.First || !rc::Stepped(Cue.Step, Under, Runner.T, Beat)) continue;
			if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->PlayNamed(Cue.Name, Cue.Variants, Cue.Volume);
		}
	}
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

// ---------- cueva ----------
void ARCVals::PaintCave()
{
	for (const TCHAR* Slot : {TEXT("M_cuPiedra"), TEXT("M_cuPieza"), TEXT("M_cuTecho"), TEXT("M_cuCartel")})
	{
		UMaterialInterface* Base = RCValsFile::Material(Slot);
		if (Base) Paints.Add(Slot, UMaterialInstanceDynamic::Create(Base, this));
	}
}

void ARCVals::Quiet(UStaticMeshComponent& Part)
{
	Part.bAffectDynamicIndirectLighting = false;
	Part.bAffectDistanceFieldLighting = false;
	Part.bVisibleInRayTracing = false;
	Part.SetLightingChannels(false, false, true); // el sol da en los canales 0 y 2; la luz de las velas, solo en el 0
	Part.MarkRenderStateDirty();
}

void ARCVals::DressCave(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	TArray<UStaticMeshComponent*> LevelParts;
	LevelActor->GetComponents(LevelParts);
	for (UStaticMeshComponent* Part : LevelParts)
	{
		for (const FName& Slot : Part->GetMaterialSlotNames())
		{
			if (!Slot.ToString().Contains(TEXT("M_cu"))) continue;
			Quiet(*Part);
			break;
		}
	}
	// el techo y el fondo no hacen sombra: el sol entra recortado en haces (M_RC_Cueva_Sol)
	for (const TCHAR* Name : {TEXT("SM_Cueva_Lejos"), TEXT("SM_Cueva_Techo"), TEXT("SM_Cueva_Carteles")})
	{
		UStaticMeshComponent* Part = AddMesh(Name);
		if (!Part) continue;
		Quiet(*Part);
		Part->SetCastShadow(false);
	}
	Boat = AddMesh(TEXT("SM_Cueva_Barca"));
	if (Boat) Quiet(*Boat);

	for (const TCHAR* Name : {TEXT("Lago"), TEXT("Haces"), TEXT("Halo"), TEXT("Cascada"), TEXT("Motas")})
	{
		UMaterialInterface* Paint = Material(FString(TEXT("M_RC_Cueva_")) + Name);
		UStaticMeshComponent* Part = Paint ? AddMesh(FString(TEXT("SM_Cueva_")) + Name, Paint) : nullptr;
		if (!Part) continue;
		Part->SetCastShadow(false);
		if (FCString::Strcmp(Name, TEXT("Lago")) == 0) Part->SetTranslucentSortPriority(-10); // detrás de todas las luces
		if (FCString::Strcmp(Name, TEXT("Motas")) == 0) Part->SetBoundsScale(1.1f);           // el material las mueve 80 cm
	}

	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UMaterialInterface* Flame = Material(TEXT("M_RC_Cueva_Llama"));
	constexpr double Glow = 2.4; // GLOW_SIZE en rc_cave_shaders.py
	const auto Four = [&Json](const TCHAR* Key, auto&& Use)
	{
		const TArray<TSharedPtr<FJsonValue>>* Points = nullptr;
		if (!Json->TryGetArrayField(Key, Points) || !Points) return;
		for (const TSharedPtr<FJsonValue>& Value : *Points)
		{
			const TArray<TSharedPtr<FJsonValue>>& Item = Value->AsArray();
			if (Item.Num() == 4) Use(rc::Vec3{Item[0]->AsNumber(), Item[1]->AsNumber(), Item[2]->AsNumber()}, Item[3]->AsNumber());
		}
	};
	if (UInstancedStaticMeshComponent* Flames = AddInstances(Ball, Flame, 0))
	{
		Four(TEXT("halos_cueva"), [Flames](const rc::Vec3& At, double Size) { Flames->AddInstance(FTransform(FQuat::Identity, RCConv::Position(At), FVector(Size * Glow))); });
	}
	if (Flame && Boat)
	{
		BoatFlame = AddShape(Ball, Flame);
		if (BoatFlame)
		{
			BoatFlame->SetCastShadow(false);
			BoatFlame->SetRelativeScale3D(FVector(1.8 * Glow));
		}
	}

	// En la piedra la luz de las velas va pintada. Al ratón se la da una sola luz que resume las que tiene cerca (Follow)
	Four(TEXT("faroles"), [this](const rc::Vec3& At, double I) { Candles.push_back({At, I}); });
	CandleGlow = AddLight<UPointLightComponent>(TEXT("ffffff"), 0.f);
	CandleGlow->SetLightColor(FLinearColor(1.f, 0.56f, 0.22f));
	CandleGlow->SetIntensityUnits(ELightUnits::Candelas);
	CandleGlow->SetIntensity(0.f);
	CandleGlow->SetAttenuationRadius(1500.f);

	for (const FObj& Item : List(Json, TEXT("lecciones"))) Lessons.Add({Str(Item, TEXT("id")), Num(Item, TEXT("desde")), Num(Item, TEXT("hasta"))});
}

FString ARCVals::LessonAt(double Forward) const
{
	FString Found;
	for (const FLesson& Lesson : Lessons)
	{
		if (Forward >= Lesson.From && Forward < Lesson.To) Found = Lesson.Id; // si dos se juntan, la última
	}
	return Found;
}

// ---------- sonidos propios del lugar ----------
void ARCVals::ReadCues(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	for (const FObj& Item : List(Json, TEXT("sonidos")))
	{
		FCue Cue;
		Cue.Name = Str(Item, TEXT("s"));
		Cue.Variants = static_cast<int32>(Num(Item, TEXT("n")));
		Cue.Volume = static_cast<float>(Num(Item, TEXT("vol")));
		Cue.Where = {Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))};
		Cue.bEverywhere = !Item->HasField(TEXT("x")); // sin sitio propio: se oye igual en todo el lugar
		Cue.Cycle = Num(Item, TEXT("ciclo"));  // al compás: suena cuando el ciclo pasa por "pasa"
		Cue.Phase = Num(Item, TEXT("fase"));
		Cue.At = Num(Item, TEXT("pasa"));
		Cue.Least = Num(Item, TEXT("cada"));   // suelto: al azar, entre "cada" y "hasta" segundos
		Cue.Most = FMath::Max(Cue.Least, Num(Item, TEXT("hasta")));
		Item->TryGetBoolField(TEXT("bucle"), Cue.bLoop);
		const TArray<TSharedPtr<FJsonValue>>* Range = nullptr; // al pisar esos móviles y, con "repite", otra vez cada tantos compases
		if (Item->TryGetArrayField(TEXT("pisa"), Range) && Range && Range->Num() == 2)
		{
			Cue.Step.First = static_cast<int32>((*Range)[0]->AsNumber());
			Cue.Step.Last = static_cast<int32>((*Range)[1]->AsNumber());
			Cue.Step.Every = Num(Item, TEXT("repite"));
		}
		if (!Cue.Name.IsEmpty()) Cues.Add(Cue);
	}
}

void ARCVals::PlayCues(double Before, double Time, const FVector& Camera)
{
	URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>();
	// lleno a 4 m de la cámara y nada a 25 m, como las demás piezas
	const auto Near = [](double Distance) { return static_cast<float>(FMath::Clamp((2500 - Distance) / 2100, 0.0, 1.0)); };
	// continuos: hasta dos distintos. El que sale de varios sitios se oye desde el más cercano
	FString Loops[2];
	float LoopVolume[2] = {};
	for (FCue& Cue : Cues)
	{
		const float Loud = Cue.Volume * (Cue.bEverywhere ? 1.f : Near(FVector::Dist(RCConv::Position(Cue.Where), Camera)));
		if (Cue.bLoop)
		{
			const int32 Slot = Loops[0].IsEmpty() || Loops[0] == Cue.Name ? 0 : 1;
			if (Slot == 1 && !Loops[1].IsEmpty() && Loops[1] != Cue.Name) continue;
			Loops[Slot] = Cue.Name;
			LoopVolume[Slot] = FMath::Max(LoopVolume[Slot], Loud);
		}
		else if (Cue.Cycle > 0)
		{
			if (rc::Passed(Before, Time, Beat, Cue.Cycle, Cue.Phase, Cue.At)) Audio->PlayNamed(Cue.Name, Cue.Variants, Loud);
		}
		else if (Cue.Least > 0 && (Time >= Cue.Next || Cue.Next > Time + Cue.Most)) // lo segundo: se empezó de nuevo
		{
			// una gota desde un punto cualquiera, a 6-15 m
			if (Cue.Next >= 0 && Time >= Cue.Next) Audio->PlayNamed(Cue.Name, Cue.Variants, Cue.Volume * Near(FMath::FRandRange(600.0, 1500.0)));
			Cue.Next = Time + FMath::FRandRange(Cue.Least, Cue.Most);
		}
	}
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		if (!Loops[Slot].IsEmpty()) Audio->SetAmbient(Loops[Slot], LoopVolume[Slot], Slot);
	}
}

// ---------- puerto de los cerros ----------
UInstancedStaticMeshComponent* ARCVals::AddHalos(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	UInstancedStaticMeshComponent* Halos = AddInstances(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")), Material(TEXT("M_RC_Halo")), 3);
	if (!Halos) return nullptr;
	for (const FObj& Item : List(Json, TEXT("halos")))
	{
		const FLinearColor Color = Hex(*Str(Item, TEXT("c"))) * static_cast<float>(Num(Item, TEXT("a"), 1));
		const int32 Index = Halos->AddInstance(FTransform(FQuat::Identity, RCConv::Position(Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))), FVector(Num(Item, TEXT("r"), 1))));
		Halos->SetCustomDataValue(Index, 0, Color.R);
		Halos->SetCustomDataValue(Index, 1, Color.G);
		Halos->SetCustomDataValue(Index, 2, Color.B, true);
	}
	return Halos;
}

void ARCVals::PaintHarbor()
{
	using namespace RCValsFile;
	UMaterialInstanceDynamic* Lights = Light(Hex(TEXT("ffc36b")), 1.5f);
	Paints.Add(TEXT("M_puLuz"), Lights);
	if (Lights) Beats.Add(FBeat{Lights, 1.5f, 0.9f});
	Paints.Add(TEXT("M_tjBulb"), Light(Hex(TEXT("ffc36b")), 2.2f));
	Paints.Add(TEXT("M_puFanal"), Light(Hex(TEXT("ffdf9a")), 4.6f)); // la niebla le quita un tercio de camino
}

void ARCVals::DressHarbor(const TSharedPtr<FJsonObject>& Json, const ARCLevelActor& Level)
{
	using namespace RCValsFile;
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// el fondo está a cientos de metros: no necesita sombras
	const auto Far = [this](const FString& MeshName, UMaterialInterface* Paint = nullptr)
	{
		UStaticMeshComponent* Part = AddMesh(MeshName, Paint);
		if (Part) Part->SetCastShadow(false);
		return Part;
	};
	const auto Spot = [](const FObj& Item) { return rc::Vec3{Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))}; };
	const auto Edge = [this](UStaticMeshComponent* Part, int32 Mover, bool bAwning)
	{
		UMaterialInstanceDynamic* Paint = Light(Hex(TEXT("ffc36b")), 2.f);
		if (!Part || !Paint) return;
		const TArray<FName> Slots = Part->GetMaterialSlotNames();
		for (int32 Index = 0; Index < Slots.Num(); ++Index)
		{
			if (Slots[Index].ToString().Contains(TEXT("M_puAviso"))) Part->SetMaterial(Index, Paint);
		}
		WarnEdges.Add({Mover, Paint, bAwning});
	};
	const int32 MoverCount = static_cast<int32>(Level.SimWorld.Movers.size());

	Far(TEXT("SM_Puerto_Pueblo"));
	if (UMaterialInterface* Water = Material(TEXT("M_RC_Mar_puerto")))
	{
		if (UStaticMeshComponent* Part = AddShape(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), Water))
		{
			Part->SetCastShadow(false);
			Part->SetRelativeLocation(RCConv::Position(0, Num(Json, TEXT("agua"), -130), -1500));
			Part->SetRelativeScale3D(FVector(4200, 5200, 1));
			Part->SetTranslucentSortPriority(-10); // antes que halos, humo y haz
		}
	}
	for (const FObj& Item : List(Json, TEXT("barcos")))
	{
		FBoat Ship;
		Ship.Part = Far(Str(Item, TEXT("mesh")));
		Ship.Where = Where(Item);
		if (Ship.Part) Boats.Add(Ship);
	}

	// toldos: la física mueve el choque; aquí la lona se estira y su borde va siempre con él
	for (const FObj& Item : List(Json, TEXT("toldos")))
	{
		FAwning Awning;
		Awning.Mover = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		if (Awning.Mover < 0 || Awning.Mover >= MoverCount) continue;
		const int32 Kind = static_cast<int32>(Num(Item, TEXT("n"), 1));
		Awning.What.Wall.Pos = Spot(Item);
		Awning.What.Wall.Rot = rc::FromEuler({0, Num(Item, TEXT("lado"), 1) > 0 ? 0 : UE_DOUBLE_PI, 0});
		Awning.What.Long = FMath::Max(Num(Item, TEXT("an"), 4.2), 0.2);
		Awning.What.Slide = Num(Item, TEXT("corre"), 4.4);
		Awning.What.Half = Num(Item, TEXT("largo"), 4.2) / 2 - 0.3;
		Awning.Cloth = AddMesh(FString::Printf(TEXT("SM_Puerto_Lona_%d"), Kind));
		Awning.Edge = AddMesh(FString::Printf(TEXT("SM_Puerto_Borde_%d"), Kind));
		for (UStaticMeshComponent*& Arm : Awning.Arms) Arm = AddMesh(TEXT("SM_Puerto_Brazo"));
		Awning.Glow = AddHalos(Item);
		Edge(Awning.Edge, Awning.Mover, true);
		Awnings.Add(Awning);
	}
	for (const FObj& Item : List(Json, TEXT("carros")))
	{
		FRider Rider;
		Rider.Mover = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		if (Rider.Mover < 0 || Rider.Mover >= MoverCount) continue;
		Rider.Base = Spot(Item);
		Rider.Glow = AddHalos(Item);
		if (Rider.Glow) Riders.Add(Rider);
		for (const ARCLevelActor::FMoverPart& Part : Level.GetMoverParts())
		{
			if (Part.Mover != Rider.Mover) continue;
			TArray<USceneComponent*> Inside;
			Part.Part->GetChildrenComponents(true, Inside);
			for (USceneComponent* Child : Inside) Edge(Cast<UStaticMeshComponent>(Child), Rider.Mover, false);
		}
	}
	for (const FObj& Item : List(Json, TEXT("ruedas")))
	{
		FCableWheel Wheel;
		Wheel.Part = AddMesh(TEXT("SM_Puerto_Rueda"));
		Wheel.At = Spot(Item);
		Wheel.Side = Num(Item, TEXT("s"), 1);
		if (Wheel.Part) CableWheels.Add(Wheel);
	}

	for (const FObj& Item : List(Json, TEXT("gaviotas")))
	{
		FBird Bird;
		Bird.What = {Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z")), Num(Item, TEXT("r")), Num(Item, TEXT("w")), Num(Item, TEXT("fase")), Num(Item, TEXT("s"), 1)};
		const TCHAR* const Names[] = {TEXT("SM_Puerto_Gaviota"), TEXT("SM_Puerto_Ala_D"), TEXT("SM_Puerto_Ala_I")};
		for (int32 Index = 0; Index < 3; ++Index) Bird.Parts[Index] = Far(Names[Index]);
		Birds.Add(Bird);
	}
	const FObj* One = nullptr;
	if (Json->TryGetObjectField(TEXT("gato"), One) && One)
	{
		CatAt = Where(*One);
		Cat = AddMesh(TEXT("SM_Puerto_Gato"));
	}
	const auto Triple = [](const FObj& Item, const TCHAR* Key)
	{
		rc::Vec3 Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Item->TryGetArrayField(Key, Values) && Values) Point(*Values, Out);
		return Out;
	};
	if (Json->TryGetObjectField(TEXT("lejos"), One) && One)
	{
		FarFrom = Triple(*One, TEXT("a"));
		FarAlong = Triple(*One, TEXT("d"));
		FarYaw = Num(*One, TEXT("yaw"));
		for (UStaticMeshComponent*& Car : FarCars) Car = Far(TEXT("SM_Puerto_CarroLejos"));
	}
	if (Json->TryGetObjectField(TEXT("bandera"), One) && One)
	{
		UMaterialInterface* Base = Material(TEXT("M_RC_Bandera"));
		Flag = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
		if (UStaticMeshComponent* Part = AddMesh(TEXT("SM_Puerto_Bandera"), Flag))
		{
			Part->SetRelativeLocation(RCConv::Position(Spot(*One)));
			Part->SetBoundsScale(1.3f); // el material la ondea hasta medio metro
		}
	}

	AddSmoke(Json);

	// faro
	if (Json->TryGetObjectField(TEXT("faro"), One) && One)
	{
		Lamp = Spot(*One);
		Flash = AddInstances(Ball, Material(TEXT("M_RC_Halo")), 3);
		if (Flash)
		{
			const FLinearColor Color = Hex(TEXT("ffad4a"));
			Flash->AddInstance(FTransform::Identity);
			Flash->SetCustomDataValue(0, 0, Color.R);
			Flash->SetCustomDataValue(0, 1, Color.G);
			Flash->SetCustomDataValue(0, 2, Color.B, true);
		}
	}
	UMaterialInterface* BeamPaint = Material(TEXT("M_RC_Haz_puerto"));
	Beam = Far(TEXT("SM_Puerto_Haz"), BeamPaint);
	if (Beam && !BeamPaint) Beam->SetVisibility(false); // sin su material transparente taparía la bahía
}

void ARCVals::UpdateHarbor(double Time, const FVector& Camera)
{
	using namespace RCValsFile;
	const std::vector<rc::Mover>& Movers = LevelActor->SimWorld.Movers;
	for (const FAwning& Item : Awnings)
	{
		bool bCloth = false;
		const std::vector<rc::Pose> Poses = rc::AwningAt(Item.What, rc::Glided(Movers[Item.Mover], Time), bCloth);
		Put(Item.Cloth, Poses[0]);
		if (Item.Cloth) Item.Cloth->SetVisibility(bCloth);
		Put(Item.Edge, Poses[1]);
		Put(Item.Glow, Poses[1]);
		for (int32 Side = 0; Side < 2; ++Side) Put(Item.Arms[Side], Poses[2 + Side]);
	}
	for (FWarnEdge& Item : WarnEdges)
	{
		const rc::Mover& Mover = Movers[Item.Mover];
		const double Now = rc::CycleBeat(Mover, Time), Go = Mover.Start + Mover.Open + Mover.Hold;
		const bool bLeaving = Item.bAwning ? rc::Leaving(Mover, Time) : (Now > Mover.Start - 0.6 && Now < Mover.Start + 0.1) || (Now > Go - 0.6 && Now < Go + 0.1);
		const int32 Shown = Item.bAwning && Now < 0.6 ? 2 : bLeaving ? 1 : 0;
		if (Shown == Item.Shown) continue;
		Item.Shown = Shown;
		Item.Paint->SetVectorParameterValue(ColorName, Hex(Shown == 2 ? TEXT("fff6d8") : Shown == 1 ? TEXT("38b6ff") : TEXT("ffc36b")));
		Item.Paint->SetScalarParameterValue(StrengthName, Shown == 2 ? 3.f : Item.bAwning ? 2.f : 1.8f);
	}
	UpdateRiders();
	for (const FCableWheel& Item : CableWheels)
	{
		// las dos siguen al primer carro
		Put(Item.Part, rc::CableWheel(Item.At, Item.Side, Riders.Num() ? -Movers[Riders[0].Mover].OZ : 0));
	}

	for (const FBoat& Item : Boats) Put(Item.Part, rc::Boat(Item.Where, Time));
	for (const FBird& Item : Birds)
	{
		const std::vector<rc::Pose> Poses = rc::GullAt(Item.What, Time);
		for (int32 Index = 0; Index < 3; ++Index) Put(Item.Parts[Index], Poses[Index]);
	}
	Put(Cat, rc::Breath(CatAt, Time));
	for (int32 Index = 0; Index < 2; ++Index) Put(FarCars[Index], rc::FarCar(Index, FarFrom, FarAlong, FarYaw, Time));
	if (Flag) Flag->SetScalarParameterValue(TEXT("Fase"), static_cast<float>(Time * UE_DOUBLE_PI / Beat)); // una onda cada dos compases

	UpdateSmoke(Time);

	const double Yaw = rc::BeamYaw(Time, Beat);
	rc::Pose Pose;
	Pose.Pos = Lamp;
	Pose.Rot = rc::FromEuler({0, Yaw, 0});
	Put(Beam, Pose);
	if (Flash)
	{
		const rc::Vec3 Eye{Camera.Y / 100, Camera.Z / 100, -Camera.X / 100};
		Flash->SetRelativeLocation(RCConv::Position(Lamp.X, Lamp.Y, Lamp.Z + 9));
		Flash->SetRelativeScale3D(FVector(rc::LampFlash(Yaw, Lamp, Eye)));
	}
}

// ---------- jardín de Japón ----------
void ARCVals::PaintJapan()
{
	using namespace RCValsFile;
	UMaterialInstanceDynamic* Lights = Light(Hex(TEXT("ffbe62")), 1.15f);
	Paints.Add(TEXT("M_jpLuz"), Lights);
	if (Lights) Beats.Add(FBeat{Lights, 1.15f, 0.7f});
}

void ARCVals::DressJapan(const TSharedPtr<FJsonObject>& Json, const ARCLevelActor& Level)
{
	using namespace RCValsFile;
	const auto Spot = [](const FObj& Item) { return rc::Vec3{Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))}; };
	const auto Triple = [](const FObj& Item, const TCHAR* Key)
	{
		rc::Vec3 Out;
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (Item->TryGetArrayField(Key, Values) && Values) Point(*Values, Out);
		return Out;
	};
	const int32 MoverCount = static_cast<int32>(Level.SimWorld.Movers.size());
	const auto MoverOf = [MoverCount](const FObj& Item)
	{
		const int32 Index = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		return Index < MoverCount ? Index : -1;
	};
	const auto Edge = [this, &Level](int32 Mover, bool bPaw)
	{
		UMaterialInstanceDynamic* Paint = Light(Hex(TEXT("ffc261")), 1.6f);
		if (!Paint) return;
		PaintMover(Level, Mover, TEXT("M_jpAviso"), Paint);
		TrayEdges.Add({Mover, Paint, bPaw});
	};

	AddMesh(TEXT("SM_Japon_Flores"));
	AddMesh(TEXT("SM_Japon_Verdes"));
	if (UMaterialInterface* Water = Material(TEXT("M_RC_Lago_japon")))
	{
		if (UStaticMeshComponent* Lake = AddShape(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), Water))
		{
			// a 390 m el lago ya es del color del horizonte: con este tamaño nunca se ve su borde
			Lake->SetCastShadow(false);
			Lake->SetRelativeLocation(RCConv::Position(0, Num(Json, TEXT("agua"), -9), -65));
			Lake->SetRelativeScale3D(FVector(1200, 1200, 1));
			Lake->SetTranslucentSortPriority(-10); // antes que los halos y los chorros
		}
	}

	UMaterialInterface* JetPaint = Material(TEXT("M_RC_Chorro"));
	for (const FObj& Item : List(Json, TEXT("canas")))
	{
		FReed Reed;
		Reed.Mover = MoverOf(Item);
		if (Reed.Mover < 0) continue;
		Reed.What.At = Spot(Item);
		Reed.What.Side = Num(Item, TEXT("lado"), 1);
		Reed.What.Lift = Num(Item, TEXT("alza"), 1);
		const TArray<TSharedPtr<FJsonValue>>* Mouth = nullptr;
		if (Item->TryGetArrayField(TEXT("chorro"), Mouth) && Mouth && Mouth->Num() == 2) Reed.What.Spout = {(*Mouth)[0]->AsNumber(), (*Mouth)[1]->AsNumber(), Reed.What.At.Z};
		Reed.Pipe = AddMesh(Str(Item, TEXT("mesh")));
		Reed.Jet = AddMesh(TEXT("SM_Japon_Chorro"), JetPaint);
		if (Reed.Jet) Reed.Jet->SetCastShadow(false);
		Reeds.Add(Reed);
		Edge(Reed.Mover, false);
	}
	for (const FObj& Item : List(Json, TEXT("carpas")))
	{
		FFish Fish;
		Fish.Mover = MoverOf(Item);
		if (Fish.Mover < 0) continue;
		Fish.Base = Spot(Item);
		Fish.Phase = Num(Item, TEXT("i"));
		Fish.Tail = AddMesh(Str(Item, TEXT("mesh")));
		Fishes.Add(Fish);
	}
	for (const FObj& Item : List(Json, TEXT("banderines")))
	{
		Pennants.Add({Spot(Item), Num(Item, TEXT("lado"), 1), Num(Item, TEXT("fase")), static_cast<int32>(Num(Item, TEXT("j"))), AddMesh(Str(Item, TEXT("mesh")))});
	}
	const FObj* One = nullptr;
	if (Json->TryGetObjectField(TEXT("gato"), One) && One)
	{
		CatMover = MoverOf(*One);
		CatShoulder = Triple(*One, TEXT("saluda"));
		CatReach = {Triple(*One, TEXT("hombro")), Triple(*One, TEXT("codo")), Triple(*One, TEXT("mano"))};
		CatWaving = AddMesh(TEXT("SM_Japon_Saluda"));
		const TCHAR* const Names[] = {TEXT("SM_Japon_Brazo_1"), TEXT("SM_Japon_Brazo_2"), TEXT("SM_Japon_Codo")};
		for (int32 Index = 0; Index < 3; ++Index) CatArm[Index] = AddMesh(Names[Index]);
		if (CatMover >= 0) Edge(CatMover, true);
	}

	const TArray<TSharedPtr<FJsonValue>>* Rows = nullptr;
	if (Json->TryGetArrayField(TEXT("petalos"), Rows) && Rows)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Rows)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = Value->AsArray();
			if (Row.Num() == 5) Petals.Add({Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber(), Row[3]->AsNumber(), Row[4]->AsNumber()});
		}
	}
	PetalParts = Petals.Num() ? AddInstances(Mesh(TEXT("SM_Japon_Petalo")), Light(Hex(TEXT("ffc2d2")), 1.f), 0) : nullptr;
	if (PetalParts)
	{
		TArray<FTransform> Copies;
		Copies.Init(FTransform::Identity, Petals.Num());
		PetalParts->AddInstances(Copies, false);
	}
}

void ARCVals::UpdateJapan(double Time, const FVector& Camera)
{
	using namespace RCValsFile;
	const std::vector<rc::Mover>& Movers = LevelActor->SimWorld.Movers;
	for (const FReed& Item : Reeds)
	{
		const std::vector<rc::Pose> Poses = rc::ReedAt(Item.What, rc::Glided(Movers[Item.Mover], Time));
		Put(Item.Pipe, Poses[0]);
		Put(Item.Jet, Poses[1]);
	}
	for (FTrayEdge& Item : TrayEdges)
	{
		const rc::Mover& Mover = Movers[Item.Mover];
		const double Now = rc::CycleBeat(Mover, Time);
		const int32 Shown = rc::Leaving(Mover, Time) ? 1 : !Item.bPaw && Now > Mover.Start - 0.35 && Now < Mover.Start + Mover.Open + 0.2 ? 2 : 0;
		if (Shown == Item.Shown) continue;
		Item.Shown = Shown;
		Item.Paint->SetVectorParameterValue(ColorName, Hex(Shown == 2 ? TEXT("fff2c0") : Shown == 1 ? TEXT("35b8ff") : TEXT("ffc261")));
		Item.Paint->SetScalarParameterValue(StrengthName, Shown == 2 ? 2.2f : Shown == 1 ? 1.8f : 1.6f);
	}
	for (const FFish& Item : Fishes)
	{
		const rc::Mover& Mover = Movers[Item.Mover];
		Put(Item.Tail, rc::FishTail({Item.Base.X + Mover.OX, Item.Base.Y + Mover.OY, Item.Base.Z + Mover.OZ}, Item.Phase, Time, Beat));
	}
	for (const FPennant& Item : Pennants) Put(Item.Part, rc::Pennant(Item.At, Item.Side, Item.Phase, Item.Row, Time));
	Put(CatWaving, rc::CatWave(CatShoulder, Time, Beat));
	if (CatMover >= 0)
	{
		const std::vector<rc::Pose> Poses = rc::CatArmAt(CatReach, Movers[CatMover].OY);
		for (int32 Index = 0; Index < 3; ++Index) Put(CatArm[Index], Poses[Index]);
	}
	if (PetalParts)
	{
		const rc::Vec3 Eye{Camera.Y / 100, Camera.Z / 100, -Camera.X / 100};
		TArray<FTransform> Copies;
		Copies.Reserve(Petals.Num());
		for (const rc::Petal& Item : Petals)
		{
			const rc::Pose Pose = rc::PetalAt(Item, Eye, Time, Beat);
			const rc::Quat Q = rc::ToEngine(Pose.Rot);
			Copies.Add(FTransform(FQuat(Q.X, Q.Y, Q.Z, Q.W), RCConv::Position(Pose.Pos), FVector(1)));
		}
		PetalParts->BatchUpdateInstancesTransforms(0, Copies, false, true, true);
	}
}

// ---------- China, el dragón de papel ----------
void ARCVals::PaintMover(const ARCLevelActor& Level, int32 Mover, const TCHAR* Slot, UMaterialInterface* Paint)
{
	for (const ARCLevelActor::FMoverPart& Item : Level.GetMoverParts())
	{
		if (Item.Mover != Mover) continue;
		TArray<USceneComponent*> Children;
		Item.Part->GetChildrenComponents(true, Children);
		for (USceneComponent* Child : Children)
		{
			UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Child);
			if (!Mesh) continue;
			const TArray<FName> Slots = Mesh->GetMaterialSlotNames();
			for (int32 Index = 0; Index < Slots.Num(); ++Index)
			{
				if (Slots[Index].ToString().Contains(Slot)) Mesh->SetMaterial(Index, Paint);
			}
		}
	}
}

void ARCVals::MoveCopies(UInstancedStaticMeshComponent* Part, const std::vector<rc::Pose>& Poses)
{
	if (!Part) return;
	TArray<FTransform> Copies;
	Copies.Reserve(static_cast<int32>(Poses.size()));
	for (const rc::Pose& Pose : Poses)
	{
		const rc::Quat Q = rc::ToEngine(Pose.Rot);
		Copies.Add(FTransform(FQuat(Q.X, Q.Y, Q.Z, Q.W), RCConv::Position(Pose.Pos), RCConv::Scale(Pose.Scale)));
	}
	if (Part->GetInstanceCount() != Copies.Num())
	{
		Part->ClearInstances();
		Part->AddInstances(Copies, false);
	}
	else Part->BatchUpdateInstancesTransforms(0, Copies, false, true, true);
}

void ARCVals::PaintChina()
{
	using namespace RCValsFile;
	UMaterialInstanceDynamic* Lights = Light(Hex(TEXT("ffbe52")), 1.15f);
	Paints.Add(TEXT("M_chLuz"), Lights);
	if (Lights) Beats.Add(FBeat{Lights, 1.15f, 0.7f});
}

void ARCVals::DressChina(const TSharedPtr<FJsonObject>& Json, const ARCLevelActor& Level)
{
	using namespace RCValsFile;
	AddMesh(TEXT("SM_China_Verdes"));
	AddMesh(TEXT("SM_China_Penas_Static"), Material(TEXT("M_RC_Pena")));
	AddMesh(TEXT("SM_China_Cuello"));
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (UMaterialInterface* Mist = Material(TEXT("M_RC_Nubes_china")))
	{
		if (UStaticMeshComponent* Clouds = AddShape(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")), Mist))
		{
			// a 380 m ya son del color del horizonte: con este tamaño nunca se ve su borde
			Clouds->SetCastShadow(false);
			Clouds->SetRelativeLocation(RCConv::Position(0, Num(Json, TEXT("nubes"), -10), -75));
			Clouds->SetRelativeScale3D(FVector(1200, 1200, 1));
			Clouds->SetTranslucentSortPriority(-10); // antes que los halos
		}
	}

	const std::vector<rc::Mover>& Movers = Level.SimWorld.Movers;
	const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
	if (Json->TryGetArrayField(TEXT("faroles"), Values) && Values)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const int32 Mover = static_cast<int32>(Value->AsNumber());
			UMaterialInstanceDynamic* Paint = Mover >= 0 && Mover < static_cast<int32>(Movers.size()) ? Light(Hex(TEXT("ffc261")), 1.6f) : nullptr;
			if (!Paint) continue;
			PaintMover(Level, Mover, TEXT("M_chAviso"), Paint);
			LampEdges.Add({Paint, Movers[Mover].Ph, Movers[Mover].Cycle});
		}
	}

	const FObj* One = nullptr;
	if (Json->TryGetObjectField(TEXT("dragon"), One) && One)
	{
		const FObj& Item = *One;
		Dragon.X = Num(Item, TEXT("x"));
		Dragon.Y = Num(Item, TEXT("y"));
		Dragon.From = Num(Item, TEXT("f"));
		Dragon.Rise = Num(Item, TEXT("sube"));
		Dragon.Long = FMath::Max(Num(Item, TEXT("largo"), 1), 0.01);
		Dragon.Wide = Num(Item, TEXT("ancho"), 3);
		Dragon.Side = Num(Item, TEXT("amp"));
		Dragon.High = Num(Item, TEXT("alto"));
		Dragon.Wave = FMath::Max(Num(Item, TEXT("onda"), 24), 0.01);
		Dragon.Cycle = FMath::Max(Num(Item, TEXT("ciclo"), 6), 0.01);
		Dragon.Calm = FMath::Max(Num(Item, TEXT("calma"), 8), 0.01);
		DragonRows = static_cast<int32>(Num(Item, TEXT("aletas")));
		if (Item->TryGetArrayField(TEXT("cabeza"), Values) && Values) Point(*Values, DragonHeadAt);
		if (Item->TryGetArrayField(TEXT("perla"), Values) && Values) Point(*Values, DragonPearlAt);

		const auto Body = [this](const TCHAR* Part, const TCHAR* Paint) -> UMaterialInstanceDynamic*
		{
			UMaterialInterface* Base = Material(Paint);
			UMaterialInstanceDynamic* Made = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
			UStaticMeshComponent* Strip = AddMesh(Part, Made);
			if (Strip) Strip->SetBoundsScale(1.3f); // el material aparta el cuerpo hasta 2 m
			return Made;
		};
		DragonBack = Body(TEXT("SM_China_Lomo"), TEXT("M_RC_Dragon_Lomo"));
		DragonScales = Body(TEXT("SM_China_Escamas"), TEXT("M_RC_Dragon_Escamas"));
		const TCHAR* const Fins[] = {TEXT("SM_China_Aleta_D"), TEXT("SM_China_Aleta_I")};
		for (int32 Side = 0; Side < 2; ++Side)
		{
			DragonFin[Side] = AddInstances(Mesh(Fins[Side]), Material(TEXT("M_RC_Aleta")), 0);
			if (DragonFin[Side]) DragonFin[Side]->SetCastShadow(true);
		}
		if (const TObjectPtr<UMaterialInstanceDynamic>* Lights = Paints.Find(TEXT("M_chLuz"))) DragonLights = AddInstances(Ball, *Lights, 0);
		const TCHAR* const Names[] = {TEXT("SM_China_Cabeza"), TEXT("SM_China_Boca"), TEXT("SM_China_Bigote_I"), TEXT("SM_China_Bigote_D")};
		for (int32 Index = 0; Index < 4; ++Index) DragonParts[Index] = AddMesh(Names[Index]);
		DragonPearl = AddMesh(TEXT("SM_China_Perla"));
	}

	if (Json->TryGetArrayField(TEXT("globos"), Values) && Values)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TArray<TSharedPtr<FJsonValue>>& Row = Value->AsArray();
			if (Row.Num() == 5) SkyLamps.push_back({{Row[0]->AsNumber(), Row[1]->AsNumber(), Row[2]->AsNumber()}, Row[3]->AsNumber(), Row[4]->AsNumber()});
		}
		SkyLampParts = AddInstances(Mesh(TEXT("SM_China_Globo")), Light(Hex(TEXT("ff9440")), 1.5f), 0);
	}
}

void ARCVals::UpdateChina(double Time, double Beating)
{
	using namespace RCValsFile;
	for (FLampEdge& Item : LampEdges)
	{
		const int32 Shown = rc::Sinking(Item.Phase, Item.Cycle, Time, Beat) ? 1 : 0;
		if (Shown == Item.Shown) continue;
		Item.Shown = Shown;
		Item.Paint->SetVectorParameterValue(ColorName, Hex(Shown ? TEXT("35b8ff") : TEXT("ffc261")));
		Item.Paint->SetScalarParameterValue(StrengthName, Shown ? 1.7f : 1.6f);
	}
	const float Phase = static_cast<float>(rc::DragonPhase(Dragon, Time, Beat));
	if (DragonBack) DragonBack->SetScalarParameterValue(TEXT("Fase"), Phase);
	if (DragonScales)
	{
		DragonScales->SetScalarParameterValue(TEXT("Fase"), Phase);
		DragonScales->SetScalarParameterValue(StrengthName, static_cast<float>(0.42 + 0.3 * Beating));
	}
	std::vector<rc::Pose> Fins[2], Lights;
	for (int32 Index = 0; Index < DragonRows; ++Index)
	{
		const std::vector<rc::Pose> Row = rc::DragonFins(Dragon, Index, DragonRows, Time, Beat);
		Fins[0].push_back(Row[0]);
		Fins[1].push_back(Row[1]);
		Lights.push_back(Row[2]);
		Lights.push_back(Row[3]);
	}
	for (int32 Side = 0; Side < 2; ++Side) MoveCopies(DragonFin[Side], Fins[Side]);
	MoveCopies(DragonLights, Lights);
	const std::vector<rc::Pose> Head = rc::DragonHead(DragonHeadAt, Time, Beat);
	for (int32 Index = 0; Index < 4; ++Index) Put(DragonParts[Index], Head[Index]);
	Put(DragonPearl, rc::DragonPearl(DragonPearlAt, Time, Beat));
	std::vector<rc::Pose> Lamps;
	for (const rc::SkyLamp& Item : SkyLamps) Lamps.push_back(rc::SkyLampAt(Item, Time, Beat));
	MoveCopies(SkyLampParts, Lamps);
}

// ---------- cocina de la abuela ----------
void ARCVals::AddSmoke(const TSharedPtr<FJsonObject>& Json)
{
	using namespace RCValsFile;
	UStaticMesh* Ball = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// el humo usa el mismo material que París
	for (const FObj& Item : List(Json, TEXT("humo"))) Chimneys.Add(Where(Item));
	if (UMaterialInterface* Base = Chimneys.Num() ? Material(TEXT("M_RCSmoke")) : nullptr)
	{
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
		Paint->SetVectorParameterValue(ColorName, Sky == TEXT("abuela") ? FLinearColor(0.5f, 0.42f, 0.4f) : FLinearColor(0.46f, 0.23f, 0.31f));
		Paint->SetScalarParameterValue(TEXT("Gain"), 1.2f);
		Smoke = AddInstances(Ball, Paint, 1);
		TArray<FTransform> Copies;
		Copies.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.01)), Chimneys.Num() * HarborPuffs);
		if (Smoke) Smoke->AddInstances(Copies, false);
	}
}

void ARCVals::UpdateSmoke(double Time)
{
	using namespace RCValsFile;
	if (!Smoke) return;
	TArray<FTransform> Copies;
	Copies.Reserve(Chimneys.Num() * HarborPuffs);
	const double Thick = Sky == TEXT("abuela") ? 0.35 : 1; // vapor fino: el camino pasa por dentro
	for (const rc::Place& Chimney : Chimneys)
	{
		for (int32 Index = 0; Index < HarborPuffs; ++Index)
		{
			double Alpha = 0;
			const rc::Pose Pose = rc::Puff(Chimney, Index, HarborPuffs, Time, Alpha);
			Smoke->SetCustomDataValue(Copies.Num(), 0, static_cast<float>(Alpha * Thick), false);
			Copies.Add(FTransform(FQuat::Identity, RCConv::Position(Pose.Pos), RCConv::Scale(Pose.Scale)));
		}
	}
	Smoke->BatchUpdateInstancesTransforms(0, Copies, false, true, true);
}

void ARCVals::UpdateRiders()
{
	for (const FRider& Item : Riders)
	{
		const rc::Mover& Mover = LevelActor->SimWorld.Movers[Item.Mover];
		Item.Glow->SetRelativeLocation(RCConv::Position(Item.Base.X + Mover.OX, Item.Base.Y + Mover.OY, Item.Base.Z + Mover.OZ));
	}
}

void ARCVals::PaintKitchen()
{
	using namespace RCValsFile;
	UMaterialInstanceDynamic* Lights = Light(Hex(TEXT("ffc36b")), 1.35f);
	Paints.Add(TEXT("M_koLuz"), Lights);
	if (Lights) Beats.Add(FBeat{Lights, 1.35f, 0.8f});
	Paints.Add(TEXT("M_tjBulb"), Light(Hex(TEXT("ffc36b")), 2.2f));
	Paints.Add(TEXT("M_koBrasa"), Light(Hex(TEXT("ff6a1c")), 1.f));
	Paints.Add(TEXT("M_koFondo"), Light(Hex(TEXT("17323f")), 1.f));
}

void ARCVals::DressKitchen(const TSharedPtr<FJsonObject>& Json, const ARCLevelActor& Level)
{
	using namespace RCValsFile;
	// el cuarto taparía el sol, y lo pequeño y las lámparas no hacen sombra en el prototipo
	const auto Unshaded = [this](const TCHAR* MeshName, UMaterialInterface* Paint = nullptr)
	{
		UStaticMeshComponent* Part = AddMesh(MeshName, Paint);
		if (Part) Part->SetCastShadow(false);
		return Part;
	};
	Unshaded(TEXT("SM_Abuela_Cuarto_Static"));
	Unshaded(TEXT("SM_Abuela_Luces_Static"));
	Unshaded(TEXT("SM_Abuela_Lluvia"), Material(TEXT("M_RC_Abuela_Lluvia")));
	Unshaded(TEXT("SM_Abuela_Vidrio"), Material(TEXT("M_RC_Abuela_Vidrio")));
	Needle = Unshaded(TEXT("SM_Abuela_Aguja"));
	const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
	if (Json->TryGetArrayField(TEXT("aguja"), Values) && Values) Point(*Values, NeedleAt);

	const int32 MoverCount = static_cast<int32>(Level.SimWorld.Movers.size());
	const TCHAR* const Lists[] = {TEXT("panes"), TEXT("teclas")};
	for (int32 Kind = 0; Kind < 2; ++Kind)
	{
		if (!Json->TryGetArrayField(Lists[Kind], Values) || !Values) continue;
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const int32 Mover = static_cast<int32>(Value->AsNumber());
			UMaterialInstanceDynamic* Paint = Mover >= 0 && Mover < MoverCount ? Light(Hex(TEXT("ffc36b")), 1.7f) : nullptr;
			if (!Paint) continue;
			PaintMover(Level, Mover, TEXT("M_koAviso"), Paint);
			KitchenEdges.Add({Mover, Paint, Kind == 1});
		}
	}
	for (const FObj& Item : List(Json, TEXT("montados")))
	{
		FRider Rider;
		Rider.Mover = static_cast<int32>(Num(Item, TEXT("mover"), -1));
		if (Rider.Mover < 0 || Rider.Mover >= MoverCount) continue;
		Rider.Base = {Num(Item, TEXT("x")), Num(Item, TEXT("y")), Num(Item, TEXT("z"))};
		Rider.Glow = AddHalos(Item);
		if (Rider.Glow) Riders.Add(Rider);
	}
	AddSmoke(Json);
}

void ARCVals::UpdateKitchen(double Time)
{
	using namespace RCValsFile;
	for (FKitchenEdge& Item : KitchenEdges)
	{
		const int32 Shown = rc::EdgeWarns(LevelActor->SimWorld.Movers[Item.Mover], Time, Item.bKey) ? 1 : 0;
		if (Shown == Item.Shown) continue;
		Item.Shown = Shown;
		Item.Paint->SetVectorParameterValue(ColorName, Hex(!Shown ? TEXT("ffc36b") : Item.bKey ? TEXT("38b6ff") : TEXT("ff5a1f")));
		Item.Paint->SetScalarParameterValue(StrengthName, !Shown ? 1.7f : Item.bKey ? 2.f : 2.2f);
	}
	UpdateRiders();
	UpdateSmoke(Time);
	Put(Needle, rc::RadioNeedle(NeedleAt, Time, Beat));
}

// ---------- cada cuadro ----------
void ARCVals::Sounds(double Time, const FVector& Camera)
{
	const double Before = HeardAt;
	HeardAt = Time;
	URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>();
	if (!Audio || Before < 0 || Time <= Before || Time - Before > 0.5) return; // recién cargado, en pausa o vuelto a empezar

	PlayCues(Before, Time, Camera);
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
	else if (Cues.FindByPredicate([](const FCue& Cue) { return Cue.bLoop; })) // en el menú y en pausa, callado
	{
		if (URCAudioSubsystem* Audio = GetGameInstance()->GetSubsystem<URCAudioSubsystem>()) Audio->HushAmbient();
	}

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
	if (Sky == TEXT("puerto")) UpdateHarbor(Time, Camera);
	if (Sky == TEXT("japon")) UpdateJapan(Time, Camera);
	if (Sky == TEXT("china")) UpdateChina(Time, Beating);
	if (Sky == TEXT("abuela")) UpdateKitchen(Time);
	if (Boat)
	{
		const rc::Pose Pose = rc::Boat(Time);
		Put(Boat, Pose);
		if (BoatFlame) BoatFlame->SetRelativeLocation(RCConv::Position(rc::Attach(Pose, rc::BoatLamp, {}).Pos));
	}

	// el cielo y el mar de nubes acompañan a la cámara
	if (Dome) Dome->SetWorldLocation(Camera);
	if (Sea) Sea->SetWorldLocation(FVector(Camera.X, Camera.Y, -1300));
}
