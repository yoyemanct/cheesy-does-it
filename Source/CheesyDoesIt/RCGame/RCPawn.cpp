#include "RCGame/RCPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RCGame/RCAssets.h"
#include "RCGame/RCEnvironment.h"
#include "RCGame/RCGameMode.h"
#include "CheesyDoesIt.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

ARCPawn::ARCPawn()
{
	PrimaryActorTick.bCanEverTick = false;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	RigRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RigRoot"));
	RigRoot->SetupAttachment(Root);
	LeanRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LeanRoot"));
	LeanRoot->SetupAttachment(RigRoot);
	MouseRoot = CreateDefaultSubobject<USceneComponent>(TEXT("MouseRoot"));
	MouseRoot->SetupAttachment(Root);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->bUsePawnControlRotation = false;
	Camera->bConstrainAspectRatio = false;
	MenuLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MenuLight"));
	MenuLight->SetupAttachment(Root);
	MenuLight->SetMobility(EComponentMobility::Movable);
	MenuLight->SetIntensityUnits(ELightUnits::Candelas);
	MenuLight->SetAttenuationRadius(650.f);
	MenuLight->SetSourceRadius(45.f); // grande: luz suave
	MenuLight->SetSoftSourceRadius(60.f);
	MenuLight->SetSpecularScale(0.3f);
	MenuLight->SetCastShadows(false);
	MenuLight->SetLightColor(FLinearColor(1.f, 0.9f, 0.78f));
	MenuLight->SetVisibility(false);
}

void ARCPawn::LoadMouseRest()
{
	if (bRestLoaded) return;
	bRestLoaded = true;
	FString Text;
	TSharedPtr<FJsonObject> Json;
	const FString File = FPaths::ProjectContentDir() / TEXT("Data/mouse.json");
	const bool bRead = FFileHelper::LoadFileToString(Text, *File) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Json) && Json.IsValid();
	const TArray<TSharedPtr<FJsonValue>>* Parts = nullptr;
	if (!bRead || !Json->TryGetArrayField(TEXT("parts"), Parts) || !Parts)
	{
		UE_LOG(LogCheesyDoesIt, Warning, TEXT("No se pudo leer Content/Data/mouse.json: uso las medidas del prototipo."));
		return;
	}
	const auto ReadVector = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Key, rc::Vec3& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Object->TryGetArrayField(Key, Values) || !Values || Values->Num() != 3) return false;
		return (*Values)[0]->TryGetNumber(Out.X) && (*Values)[1]->TryGetNumber(Out.Y) && (*Values)[2]->TryGetNumber(Out.Z);
	};
	for (const TSharedPtr<FJsonValue>& Value : *Parts)
	{
		const TSharedPtr<FJsonObject>* Item = nullptr;
		if (!Value.IsValid() || !Value->TryGetObject(Item) || !Item) continue;
		FString Name, ParentName;
		rc::Vec3 Pos, Rot;
		if (!(*Item)->TryGetStringField(TEXT("name"), Name) || !ReadVector(*Item, TEXT("pos"), Pos) || !ReadVector(*Item, TEXT("rot"), Rot)) continue;
		(*Item)->TryGetStringField(TEXT("parent"), ParentName);
		Rig.Mouse.SetRest(std::string(TCHAR_TO_UTF8(*Name)), std::string(TCHAR_TO_UTF8(*ParentName)), Pos, Rot);
	}
}

void ARCPawn::BuildRig(rc::EWheel InWheel, const FString& WheelName, const FString& MouseSkin)
{
	LoadMouseRest();
	Wheel = InWheel;

	for (USceneComponent* Old : Built)
	{
		if (!Old) continue;
		TArray<USceneComponent*> Below;
		Old->GetChildrenComponents(true, Below);
		for (USceneComponent* Child : Below)
		{
			if (Child) Child->DestroyComponent();
		}
		Old->DestroyComponent();
	}
	Built.Reset();
	JointParts.Reset();
	JointShown.Reset();

	FRCFallback WheelShape;
	WheelShape.Shape = ERCBasic::Cylinder;
	WheelShape.Size = FVector(110, 110, 38);
	WheelShape.Rotation = FRotator(0, 0, 90); // el eje queda a lo ancho
	WheelShape.Color = FLinearColor(0.9f, 0.5f, 0.05f);
	WheelPart = RCAssets::AddPart(this, LeanRoot, TEXT("SM_Wheel_") + WheelName, WheelShape);
	Built.Add(WheelPart);

	const bool bCacao = MouseSkin == TEXT("cacao"); // no tiene mallas propias: son las del blanco con otros colores
	const FString MeshSkin = bCacao ? FString(TEXT("blanco")) : MouseSkin;
	const FLinearColor Fur = bCacao ? FLinearColor(FColor(0x5a, 0x40, 0x38)) : MouseSkin == TEXT("canela") ? FLinearColor(0.58f, 0.26f, 0.09f) : MouseSkin == TEXT("gris") ? FLinearColor(0.27f, 0.29f, 0.38f) : FLinearColor(0.95f, 0.9f, 0.85f);
	for (const rc::Joint& Joint : Rig.Mouse.Joints)
	{
		const FString Name = UTF8_TO_TCHAR(Joint.Name.c_str());
		FRCFallback Shape;
		Shape.Shape = ERCBasic::Sphere;
		Shape.Color = Fur;
		if (Name == TEXT("body")) { Shape.Size = FVector(38, 40, 44); Shape.Offset = FVector(0, 0, 15); }
		else if (Name == TEXT("head")) { Shape.Size = FVector(43, 45, 41); Shape.Offset = FVector(0, 0, 9); }
		else if (Name.StartsWith(TEXT("ear"))) { Shape.Size = FVector(7, 30, 30); Shape.Offset = FVector(0, 0, 7); }
		else if (Name.StartsWith(TEXT("eye"))) { Shape.Size = FVector(6, 9, 12); Shape.Color = FLinearColor(0.01f, 0.01f, 0.01f); }
		else if (Name.StartsWith(TEXT("arm"))) { Shape.Size = FVector(9, 9, 20); Shape.Offset = FVector(0, 0, -8); }
		else if (Name.StartsWith(TEXT("leg"))) { Shape.Size = FVector(13, 11, 16); Shape.Offset = FVector(0, 0, -6); }
		else if (Name.StartsWith(TEXT("scarf"))) { Shape.Shape = ERCBasic::Cube; Shape.Size = FVector(2.4, 7.8, 8); Shape.Offset = FVector(0, 0, -3.6); Shape.Color = FLinearColor(0.02f, 0.32f, 0.35f); }
		else if (Name.StartsWith(TEXT("tail"))) { Shape.Size = FVector(9, 4, 4); Shape.Offset = FVector(-3.4, 0, 0); Shape.Color = FLinearColor(0.9f, 0.35f, 0.35f); }
		else if (Name == TEXT("stars")) { Shape.Size = FVector(60, 60, 3); Shape.Color = FLinearColor(1.f, 0.55f, 0.02f); }
		else if (Name == TEXT("mouth")) { Shape.Size = FVector(6, 8, 8); Shape.Color = FLinearColor(FColor(0x5a, 0x14, 0x20)); Shape.bShadow = false; }
		else if (Name.StartsWith(TEXT("sweat"))) { Shape.Size = FVector(5.2); Shape.Color = FLinearColor(FColor(0xbf, 0xe6, 0xf5)); Shape.bShadow = false; }
		else Shape.Size = FVector(12);
		const bool bBasic = Name == TEXT("mouth") || Name.StartsWith(TEXT("sweat")); // no tienen malla propia
		// los padres siempre van antes que los hijos
		const int32 ParentIndex = Rig.Mouse.Find(Joint.Parent);
		USceneComponent* ParentPart = JointParts.IsValidIndex(ParentIndex) ? JointParts[ParentIndex] : MouseRoot.Get();
		USceneComponent* Part = bBasic ? RCAssets::AddBasic(this, ParentPart, Shape) : RCAssets::AddPart(this, ParentPart, TEXT("SM_Mouse_") + MeshSkin + TEXT("_") + Name, Shape);
		if (bCacao) DyeCacao(Part);
		if (ParentPart == MouseRoot) Built.Add(Part);
		JointParts.Add(Part);
		JointShown.Add(true);
	}
	Rig.Reset();
}

// Cambia el pelo y la bufanda del ratón blanco; el resto (hocico, orejas, puntas) queda igual
void ARCPawn::DyeCacao(USceneComponent* Part)
{
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_RCSimple.M_RCSimple"));
	TArray<USceneComponent*> Below;
	Part->GetChildrenComponents(false, Below);
	for (USceneComponent* Child : Below)
	{
		UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Child);
		if (!Mesh || !Base) continue;
		for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
		{
			const FString Name = GetNameSafe(Mesh->GetMaterial(Slot));
			const bool bFur = Name.StartsWith(TEXT("M_fbf5ee")), bScarf = Name.StartsWith(TEXT("M_1f9aa0"));
			if (!bFur && !bScarf) continue;
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
			Paint->SetVectorParameterValue(TEXT("Color"), FLinearColor(bFur ? FColor(0x5a, 0x40, 0x38) : FColor(0x8e, 0x5b, 0xd6)));
			Mesh->SetMaterial(Slot, Paint);
		}
	}
}

void ARCPawn::UpdateRig(rc::Sim& Sim, double Dt, double /*Time*/)
{
	Rig.CameraYaw = Follow.Facing; // con cámara fija nadie llama a Follow.Update y queda en 0
	Rig.Update(Sim, Wheel, Dt);
	const rc::RigFrame& F = Rig.Frame;
	const FTransform RigWorld(RCConv::Rotation(rc::Vec3{0, F.RotY, 0}), RCConv::Position(F.Pos));
	const FTransform LeanLocal(RCConv::Rotation(rc::Vec3{0, 0, F.LeanZ}), RCConv::Position(0, F.LeanY, 0));
	const FTransform MouseLocal(RCConv::Rotation(rc::Vec3{0, F.MouseRotY, 0}), RCConv::Position(F.MousePos));
	RigRoot->SetWorldTransform(RigWorld);
	LeanRoot->SetRelativeTransform(LeanLocal);
	MouseRoot->SetWorldTransform(F.bMouseInWorld ? MouseLocal : MouseLocal * LeanLocal * RigWorld);
	if (WheelPart)
	{
		WheelPart->SetRelativeTransform(FTransform(RCConv::Rotation(rc::Vec3{F.WheelRotX, 0, 0}), RCConv::Position(0, rc::Radius, 0), RCConv::Scale(rc::Vec3{F.WheelScaleX, 1, 1})));
	}
	for (int32 Index = 0; Index < JointParts.Num(); ++Index)
	{
		const rc::Joint& Joint = Rig.Mouse.Joints[Index];
		JointParts[Index]->SetRelativeTransform(FTransform(RCConv::Rotation(Joint.Rot), RCConv::Position(Joint.Pos), RCConv::Scale(Joint.Scale)));
		if (JointShown[Index] != Joint.bVisible)
		{
			JointShown[Index] = Joint.bVisible;
			JointParts[Index]->SetVisibility(Joint.bVisible, true);
		}
	}
}

FVector ARCPawn::EyeLocation() const { return Camera->GetComponentLocation(); }

void ARCPawn::UpdateCamera(const rc::Sim& Sim, bool bMenu, double Dt, double Time, double ConfettiTime, double MenuPanel)
{
	if (bMenu) Follow.UpdateMenu(Sim, Time);
	else
	{
		if (const APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			// girar la cámara: stick derecho, o arrastrar con el botón izquierdo del ratón
			double Turn = FMath::Abs(Axis(LookAction)) > 0.18f ? Axis(LookAction) * 2.4 * Dt : 0.0;
			if (Dt > 0 && PC->IsInputKeyDown(EKeys::LeftMouseButton))
			{
				float MouseX = 0.f, MouseY = 0.f;
				PC->GetInputMouseDelta(MouseX, MouseY);
				Turn += MouseX * 0.05;
			}
			Follow.Drag = rc::Clamp(Follow.Drag + Turn, -2.6, 2.6);
		}
		Follow.Update(Sim, Dt, Time, ConfettiTime);
	}
	PlaceCamera(bMenu, MenuPanel);
}

void ARCPawn::FixedCamera(const rc::CameraView& View)
{
	Follow.View = View;
	PlaceCamera(false, 0);
}

FVector ARCPawn::DrawnAt() const { return RigRoot->GetComponentLocation(); }

double ARCPawn::ScreenAspect()
{
	FVector2D View(16, 9);
	if (GEngine && GEngine->GameViewport) GEngine->GameViewport->GetViewportSize(View);
	return View.X > 1 && View.Y > 1 ? View.X / View.Y : 16.0 / 9.0;
}

void ARCPawn::PlaceCamera(bool bMenu, double MenuPanel)
{
	double Aspect = ScreenAspect();
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const ULocalPlayer* Local = PC ? PC->GetLocalPlayer() : nullptr;
	if (Local && Local->Size.X > 0 && Local->Size.Y > 0) Aspect *= Local->Size.X / Local->Size.Y; // su parte de la pantalla
	const double HalfWidth = FMath::Tan(FMath::DegreesToRadians(Follow.View.FovY) / 2) * Aspect;

	FVector Location = RCConv::Position(Follow.View.Pos);
	FRotator Rotation = (RCConv::Position(Follow.View.Look) - Location).Rotation();
	// INTERFAZ: gira la cámara (antes la corría) para dejar al ratón en el hueco libre sin salirse de la escena del menú
	if (bMenu) Rotation.Yaw -= FMath::RadiansToDegrees(FMath::Atan(HalfWidth * MenuPanel));
	Camera->SetWorldLocationAndRotation(Location, Rotation);
	const float Fill = RCLight::Get(TEXT("menu"), 15.f);
	if (MenuLight->IsVisible() != (bMenu && Fill > 0.f)) MenuLight->SetVisibility(bMenu && Fill > 0.f);
	if (bMenu && Fill > 0.f)
	{
		// delante del ratón, del lado de la cámara y algo más arriba: le quita el contraluz mire a donde mire
		const FVector Mouse = MouseRoot->GetComponentLocation() + FVector(0, 0, 50);
		const FVector ToCamera = (RCConv::Position(Follow.View.Pos) - Mouse).GetSafeNormal2D();
		MenuLight->SetWorldLocation(Mouse + ToCamera * 220.0 + FVector(0, 0, 110));
		MenuLight->SetIntensity(Fill);
	}
	Camera->SetFieldOfView(static_cast<float>(FMath::RadiansToDegrees(2 * FMath::Atan(HalfWidth))));
}

// ---------- controles ----------
UInputAction* ARCPawn::MakeAction(const TCHAR* Name, bool bAxis)
{
	UInputAction* Action = NewObject<UInputAction>(this, Name);
	Action->ValueType = bAxis ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
	return Action;
}

void ARCPawn::CreateInput()
{
	if (Mapping) return;
	Mapping = NewObject<UInputMappingContext>(this, TEXT("IMC_CheesyDoesIt"));
	const auto Map = [this](UInputAction* Action, std::initializer_list<FKey> Keys)
	{
		for (const FKey& Key : Keys) Mapping->MapKey(Action, Key);
	};
	GoAction = MakeAction(TEXT("IA_Rodar"), true);
	Map(GoAction, {EKeys::W, EKeys::Up, EKeys::Gamepad_RightTriggerAxis});
	BrakeAction = MakeAction(TEXT("IA_Frenar"), true);
	Map(BrakeAction, {EKeys::S, EKeys::Down, EKeys::Gamepad_LeftTriggerAxis});
	StickYAction = MakeAction(TEXT("IA_StickY"), true);
	Map(StickYAction, {EKeys::Gamepad_LeftY});
	LeftAction = MakeAction(TEXT("IA_Izquierda"), true);
	Map(LeftAction, {EKeys::A, EKeys::Left});
	RightAction = MakeAction(TEXT("IA_Derecha"), true);
	Map(RightAction, {EKeys::D, EKeys::Right});
	StickXAction = MakeAction(TEXT("IA_StickX"), true);
	Map(StickXAction, {EKeys::Gamepad_LeftX});
	LeanLeftAction = MakeAction(TEXT("IA_EquilibrioIzq"), true);
	Map(LeanLeftAction, {EKeys::Q, EKeys::Gamepad_LeftShoulder});
	LeanRightAction = MakeAction(TEXT("IA_EquilibrioDer"), true);
	Map(LeanRightAction, {EKeys::E, EKeys::Gamepad_RightShoulder});
	JumpAction = MakeAction(TEXT("IA_Saltar"), true);
	Map(JumpAction, {EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom});
	LookAction = MakeAction(TEXT("IA_Mirar"), true);
	Map(LookAction, {EKeys::Gamepad_RightX});
	RetryAction = MakeAction(TEXT("IA_Reintentar"), false);
	Map(RetryAction, {EKeys::F, EKeys::Gamepad_FaceButton_Left});
	RestartAction = MakeAction(TEXT("IA_Reiniciar"), false);
	Map(RestartAction, {EKeys::R, EKeys::Gamepad_Special_Left});
	PauseAction = MakeAction(TEXT("IA_Pausa"), false);
	Map(PauseAction, {EKeys::Escape, EKeys::P, EKeys::Gamepad_Special_Right});
	CameraAction = MakeAction(TEXT("IA_Camara"), false);
	Map(CameraAction, {EKeys::C, EKeys::Gamepad_FaceButton_Top});
}

void ARCPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	CreateInput();

	EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Input = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	if (!EnhancedInput || !Input)
	{
		UE_LOG(LogCheesyDoesIt, Error, TEXT("Enhanced Input no está activo: revisa Config/DefaultInput.ini."));
		return;
	}
	Input->AddMappingContext(Mapping, 0);
	for (const UInputAction* Action : {GoAction.Get(), BrakeAction.Get(), StickYAction.Get(), LeftAction.Get(), RightAction.Get(), StickXAction.Get(), LeanLeftAction.Get(), LeanRightAction.Get(), JumpAction.Get(), LookAction.Get()})
	{
		EnhancedInput->BindActionValue(Action);
	}
	EnhancedInput->BindAction(RetryAction.Get(), ETriggerEvent::Started, this, &ARCPawn::OnRetry);
	EnhancedInput->BindAction(RestartAction.Get(), ETriggerEvent::Started, this, &ARCPawn::OnRestart);
	EnhancedInput->BindAction(PauseAction.Get(), ETriggerEvent::Started, this, &ARCPawn::OnPause);
	EnhancedInput->BindAction(CameraAction.Get(), ETriggerEvent::Started, this, &ARCPawn::OnCamera);
}

float ARCPawn::Axis(const UInputAction* Action) const
{
	return EnhancedInput && Action ? EnhancedInput->GetBoundActionValue(Action).Get<float>() : 0.f;
}

rc::Input ARCPawn::ReadInput() const
{
	rc::Input In;
	const double StickX = Axis(StickXAction), StickY = Axis(StickYAction);
	In.bGo = Axis(GoAction) > 0.3f || StickY > 0.5;
	In.bBrake = Axis(BrakeAction) > 0.3f || StickY < -0.5;
	In.Steer = rc::Clamp(Axis(RightAction) - Axis(LeftAction) + (FMath::Abs(StickX) > 0.18 ? StickX : 0.0), -1, 1);
	In.Bal = rc::Clamp(Axis(LeanRightAction) - Axis(LeanLeftAction), -1, 1);
	In.bJump = Axis(JumpAction) > 0.5f;
	return In;
}

void ARCPawn::OnRetry()
{
	if (ARCGameMode* Game = GetWorld()->GetAuthGameMode<ARCGameMode>()) Game->Retry();
}

void ARCPawn::OnRestart()
{
	if (ARCGameMode* Game = GetWorld()->GetAuthGameMode<ARCGameMode>()) Game->Restart();
}

void ARCPawn::OnPause()
{
	if (ARCGameMode* Game = GetWorld()->GetAuthGameMode<ARCGameMode>()) Game->PauseRun();
}

void ARCPawn::OnCamera()
{
	Follow.NextDistance();
}
