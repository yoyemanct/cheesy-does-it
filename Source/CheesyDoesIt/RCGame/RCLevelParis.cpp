// París en formas simples del motor. Medidas en metros y ejes del prototipo (X derecha, Y arriba, -Z adelante).
#include "RCGame/RCLevelActor.h"

#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "CheesyDoesIt.h"
#include "RCGame/RCAssets.h"

namespace RCParis
{
	const FLinearColor Slate(0.27f, 0.31f, 0.44f), Cream(0.72f, 0.58f, 0.44f), Brick(0.45f, 0.13f, 0.05f), Iron(0.015f, 0.018f, 0.035f);
	constexpr double Street = -60;    // suelo de la ciudad
	constexpr double CityTop = -7;    // todos los edificios de fondo, por debajo de donde se pierde al caer
	constexpr double Hanger = 7;      // alto del nudo de las 4 cuerdas sobre la cesta: cabe el salto más alto
	constexpr double PulleyBeam = 12.6;
	constexpr double BalloonLift = 34, BalloonR = 17;
}

UMaterialInterface* ARCLevelActor::Paint(const FLinearColor& Color, float Rough)
{
	const FString Key = Color.ToString() + FString::SanitizeFloat(Rough);
	if (const TObjectPtr<UMaterialInterface>* Found = Paints.Find(Key)) return *Found;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RCSimple.M_RCSimple"));
	if (!Base)
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("Falta M_RCSimple: ejecuta Content/Python/make_paris_materials.py."));
		return nullptr;
	}
	UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Base, this);
	Made->SetVectorParameterValue(TEXT("Color"), Color);
	Made->SetScalarParameterValue(TEXT("Rough"), Rough);
	Paints.Add(Key, Made);
	return Made;
}

USceneComponent* ARCLevelActor::AddBlock(USceneComponent* Parent, const rc::Vec3& Low, const rc::Vec3& High, const FLinearColor& Color)
{
	FRCFallback Shape;
	Shape.Size = RCConv::Size(High.X - Low.X, High.Y - Low.Y, High.Z - Low.Z);
	Shape.Offset = RCConv::Position((Low.X + High.X) / 2, (Low.Y + High.Y) / 2, (Low.Z + High.Z) / 2);
	Shape.Material = Paint(Color);
	return RCAssets::AddBasic(this, Parent, Shape);
}

USceneComponent* ARCLevelActor::AddRope(USceneComponent* Parent, const rc::Vec3& From, const rc::Vec3& To, double Width)
{
	const FVector A = RCConv::Position(From), B = RCConv::Position(To);
	FRCFallback Shape;
	Shape.Shape = ERCBasic::Cylinder;
	Shape.Size = FVector(Width * 100, Width * 100, FVector::Distance(A, B));
	Shape.Offset = (A + B) / 2;
	Shape.Rotation = FRotationMatrix::MakeFromZ(B - A).Rotator();
	Shape.Material = Paint(RCParis::Iron, 0.6f);
	return RCAssets::AddBasic(this, Parent, Shape);
}

// Joint está en el punto de reposo de la pieza y se mueve con ella
void ARCLevelActor::DressParisMover(USceneComponent* Joint, const FString& MeshName, const rc::Mover& Mover, const rc::Vec3& Base)
{
	using namespace RCParis;
	if (MeshName == TEXT("SM_Mover_Farol")) AddRope(Joint, rc::Vec3{0, 0, 0}, rc::Vec3{0, -Mover.L, 0}, 0.07);
	else if (MeshName == TEXT("SM_Mover_Cesta"))
	{
		for (const double X : {-1.4, 1.4})
		{
			for (const double Z : {-1.4, 1.4}) AddRope(Joint, rc::Vec3{X, -0.3, Z}, rc::Vec3{X * 0.06, Hanger, Z * 0.06}, 0.07);
		}
		// tramo recto hasta la viga: UpdateParis lo estira y lo acorta
		FRCFallback Shape;
		Shape.Shape = ERCBasic::Cylinder;
		Shape.Size = FVector(9, 9, 100);
		Shape.Offset = FVector(0, 0, 50);
		Shape.Material = Paint(Iron, 0.6f);
		FCablePart Cable;
		Cable.Part = RCAssets::AddBasic(this, Root, Shape);
		Cable.Mover = static_cast<int32>(&Mover - SimWorld.Movers.data());
		Cable.Foot = rc::Vec3{Base.X, Base.Y + Hanger, Base.Z};
		Cable.Top = PulleyBeam;
		Cables.Add(Cable);
	}
	else if (MeshName == TEXT("SM_Mover_Globo"))
	{
		FRCFallback Ball;
		Ball.Shape = ERCBasic::Sphere;
		Ball.Size = FVector(BalloonR * 200);
		Ball.Offset = RCConv::Position(0, BalloonLift, 0);
		Ball.Material = Paint(FLinearColor(0.62f, 0.012f, 0.02f), 0.45f);
		RCAssets::AddBasic(this, Joint, Ball);
		const double Side = 7.6, Up = BalloonLift - FMath::Sqrt(BalloonR * BalloonR - 2 * Side * Side) + 0.3;
		for (const double X : {-1.0, 1.0})
		{
			for (const double Z : {-1.0, 1.0}) AddRope(Joint, rc::Vec3{X * 4.8, -0.4, Z * 4.8}, rc::Vec3{X * Side, Up, Z * Side}, 0.16);
		}
	}
}

void ARCLevelActor::UpdateParis()
{
	for (const FCablePart& Cable : Cables)
	{
		const double Y = Cable.Foot.Y + SimWorld.Movers[Cable.Mover].OY;
		Cable.Part->SetRelativeLocation(RCConv::Position(Cable.Foot.X, Y, Cable.Foot.Z));
		Cable.Part->SetRelativeScale3D(FVector(1, 1, FMath::Max(0.01, Cable.Top - Y)));
	}
}

void ARCLevelActor::BuildParis()
{
	using namespace RCParis;

	// --- tejados de la ruta: losa gris azulada del tamaño exacto del colisionador y edificio crema algo más estrecho
	for (const rc::Collider& Col : SimWorld.Cols)
	{
		if (Col.Mover >= 0) continue;
		if (Col.Shape == rc::EShape::Cylinder)
		{
			FRCFallback Pipe;
			Pipe.Shape = ERCBasic::Cylinder;
			const double High = Col.Y0 - Col.Bot;
			Pipe.Size = RCConv::Size(Col.R * 2, High, Col.R * 2);
			Pipe.Offset = RCConv::Position(Col.CX, Col.Y0 - High / 2, Col.CZ);
			Pipe.Material = Paint(Brick);
			RCAssets::AddBasic(this, Root, Pipe);
			continue;
		}
		if (Col.Shape != rc::EShape::Box) continue;
		const bool bPlank = Col.Y0 - Col.Bot < 1.5; // la pasarela de ladrillo
		const double Slab = bPlank ? Col.Y0 - Col.Bot : 0.9, Inset = 0.35;
		AddBlock(Root, rc::Vec3{Col.X0, Col.Y0 - Slab, Col.Z0}, rc::Vec3{Col.X1, Col.Y0, Col.Z1}, bPlank ? Brick : Slate);
		AddBlock(Root, rc::Vec3{Col.X0 + Inset, Street, Col.Z0 + Inset}, rc::Vec3{Col.X1 - Inset, Col.Y0 - Slab, Col.Z1 - Inset}, Cream);
	}

	// --- ciudad de fondo: manzanas a una sola altura, fuera de la ruta
	TArray<FTransform> City;
	FRandomStream Random(1889);
	for (double Z = 90; Z > -620; Z -= 26)
	{
		for (double X = -330; X < 390; X += 24)
		{
			const double X0 = X + Random.FRandRange(0.f, 3.f), X1 = X + 24 - Random.FRandRange(3.f, 7.f);
			const double Z1 = Z - Random.FRandRange(0.f, 3.f), Z0 = Z - 26 + Random.FRandRange(3.f, 8.f);
			bool bFree = true;
			for (const rc::Collider& Col : SimWorld.Cols)
			{
				if (Col.Mover >= 0 || Col.Shape != rc::EShape::Box) continue;
				if (X1 > Col.X0 - 2.5 && X0 < Col.X1 + 2.5 && Z1 > Col.Z0 - 2.5 && Z0 < Col.Z1 + 2.5) bFree = false;
			}
			if (!bFree) continue;
			City.Add(FTransform(FQuat::Identity, RCConv::Position((X0 + X1) / 2, (Street + CityTop) / 2, (Z0 + Z1) / 2), RCConv::Size(X1 - X0, CityTop - Street, Z1 - Z0) / 100.0));
		}
	}
	FRCFallback House;
	House.Material = Paint(Cream);
	House.bShadow = false;
	RCAssets::AddInstances(this, Root, House, City);
	FRCFallback Ground;
	Ground.Size = FVector(600000, 600000, 100);
	Ground.Offset = FVector(0, 0, Street * 100 - 50);
	Ground.Material = Paint(FLinearColor(0.20f, 0.10f, 0.17f));
	Ground.bShadow = false;
	RCAssets::AddBasic(this, Root, Ground);

	// --- la torre: solo silueta, sin luces. Medio ancho por altura, de 0 a 1
	constexpr double TowerX = 62, TowerZ = -640, TowerHigh = 212;
	const double Profile[][2] = {{0, 0.190}, {0.06, 0.158}, {0.12, 0.130}, {0.18, 0.106}, {0.27, 0.078}, {0.36, 0.057}, {0.48, 0.038}, {0.62, 0.025}, {0.78, 0.015}, {0.92, 0.009}, {1.0, 0.002}};
	TArray<FTransform> Tower;
	const auto Bar = [&Tower](const FVector& A, const FVector& B, double Width)
	{
		Tower.Add(FTransform(FRotationMatrix::MakeFromZ(B - A).ToQuat(), (A + B) / 2, FVector(Width, Width, FVector::Distance(A, B) / 100 + Width * 0.3)));
	};
	for (int32 Index = 0; Index + 1 < UE_ARRAY_COUNT(Profile); ++Index)
	{
		const double W0 = Profile[Index][1] * TowerHigh, W1 = Profile[Index + 1][1] * TowerHigh;
		const double Y0 = Street + Profile[Index][0] * TowerHigh, Y1 = Street + Profile[Index + 1][0] * TowerHigh;
		const double Leg = FMath::Max(0.8, W0 * 0.42); // las patas se juntan al subir
		for (const double SX : {-1.0, 1.0})
		{
			for (const double SZ : {-1.0, 1.0})
			{
				Bar(RCConv::Position(TowerX + SX * (W0 - Leg / 2), Y0, TowerZ + SZ * (W0 - Leg / 2)), RCConv::Position(TowerX + SX * FMath::Max(0.0, W1 - Leg / 2), Y1, TowerZ + SZ * FMath::Max(0.0, W1 - Leg / 2)), Leg);
			}
		}
	}
	const double Floors[][2] = {{0.18, 0.118}, {0.36, 0.068}, {0.86, 0.020}};
	for (const double (&Floor)[2] : Floors)
	{
		const double Half = Floor[1] * TowerHigh;
		Tower.Add(FTransform(FQuat::Identity, RCConv::Position(TowerX, Street + Floor[0] * TowerHigh, TowerZ), RCConv::Size(Half * 2, 3.2, Half * 2) / 100.0));
	}
	FRCFallback Metal;
	Metal.Material = Paint(FLinearColor(0.03f, 0.012f, 0.03f), 1.f);
	Metal.bShadow = false;
	RCAssets::AddInstances(this, Root, Metal, Tower);

	// --- viga de la polea, apoyada en los bordes del tejado de llegada
	for (const double X : {21.3, 35.7}) AddBlock(Root, rc::Vec3{X - 0.14, 4.4, -90.1}, rc::Vec3{X + 0.14, PulleyBeam, -89.8}, Iron);
	AddBlock(Root, rc::Vec3{21.16, PulleyBeam, -90.1}, rc::Vec3{35.84, PulleyBeam + 0.3, -89.8}, Iron);
	for (const double X : {27.0, 32.0}) AddBlock(Root, rc::Vec3{X - 0.12, PulleyBeam, -89.8}, rc::Vec3{X + 0.12, PulleyBeam + 0.24, -87.5}, Iron);

	// --- marcos de los péndulos: rodean el puente, que mide 5 m de ancho
	for (const rc::Mover& Mover : SimWorld.Movers)
	{
		if (Mover.Kind != rc::EMover::Pendulum) continue;
		const double Half = 4.1, Foot = 1.4, D = 0.13;
		for (const double Side : {-1.0, 1.0}) AddBlock(Root, rc::Vec3{Mover.X + Side * Half - D, Foot, Mover.Z - D}, rc::Vec3{Mover.X + Side * Half + D, Mover.Y, Mover.Z + D}, Iron);
		AddBlock(Root, rc::Vec3{Mover.X - Half - D, Mover.Y, Mover.Z - D}, rc::Vec3{Mover.X + Half + D, Mover.Y + D * 2, Mover.Z + D}, Iron);
		AddBlock(Root, rc::Vec3{Mover.X - Half - D, Foot - D * 2, Mover.Z - D}, rc::Vec3{Mover.X + Half + D, Foot, Mover.Z + D}, Iron);
	}

	// --- arco de meta
	if (SimWorld.Finish.bValid)
	{
		const rc::Goal& Goal = SimWorld.Finish;
		const FLinearColor Red(0.50f, 0.015f, 0.015f), White(0.85f, 0.78f, 0.66f);
		const double Half = 2.1, High = Goal.Y + 3.3;
		for (const double Side : {-1.0, 1.0}) AddBlock(Root, rc::Vec3{Goal.X + Side * Half - 0.09, Goal.Y, Goal.Z - 0.09}, rc::Vec3{Goal.X + Side * Half + 0.09, High, Goal.Z + 0.09}, Red);
		constexpr int32 Squares = 12;
		const double Step = (Half * 2 + 0.6) / Squares;
		for (int32 Index = 0; Index < Squares * 2; ++Index)
		{
			const int32 Column = Index % Squares, Row = Index / Squares;
			const double X = Goal.X - Half - 0.3 + Column * Step, Y = High - 0.7 + Row * Step;
			AddBlock(Root, rc::Vec3{X, Y, Goal.Z - 0.14}, rc::Vec3{X + Step, Y + Step, Goal.Z + 0.14}, (Column + Row) % 2 ? White : Red);
		}
	}
}
