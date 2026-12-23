#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "RCCore/RCRig.h"
#include "RCPawn.generated.h"

class UCameraComponent;
class UPointLightComponent;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class USceneComponent;

// Rueda, ratón, cámara y controles. La física la lleva ARCGameMode; aquí solo se dibuja y se leen las entradas.
UCLASS()
class ARCPawn : public APawn
{
	GENERATED_BODY()

public:
	ARCPawn();

	void BuildRig(rc::EWheel InWheel, const FString& WheelName, const FString& MouseSkin);
	rc::Input ReadInput() const;
	// Mueve las piezas y la cámara según la física. MenuPanel = parte de la pantalla que tapa el menú, 0 si no hay.
	void UpdateRig(rc::Sim& Sim, double Dt, double Time);
	void UpdateCamera(const rc::Sim& Sim, bool bMenu, double Dt, double Time, double ConfettiTime, double MenuPanel);

	// Cámara quieta de la partida entre amigos
	void FixedCamera(const rc::CameraView& View);
	static double ScreenAspect();
	FVector DrawnAt() const; // dónde está dibujada la rueda

	FVector EyeLocation() const;

	rc::PlayerRig Rig;
	rc::FollowCamera Follow;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void PlaceCamera(bool bMenu, double MenuPanel);
	void DyeCacao(USceneComponent* Part);
	void CreateInput();
	UInputAction* MakeAction(const TCHAR* Name, bool bAxis);
	void OnRetry();
	void OnRestart();
	void OnPause();
	void OnCamera();
	float Axis(const UInputAction* Action) const;
	void LoadMouseRest();

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USceneComponent> RigRoot;
	UPROPERTY() TObjectPtr<USceneComponent> LeanRoot;
	UPROPERTY() TObjectPtr<USceneComponent> MouseRoot;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;
	UPROPERTY() TObjectPtr<UPointLightComponent> MenuLight; // solo encendida en el menú

	// Hijos que BuildRig vuelve a crear
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Built;
	USceneComponent* WheelPart = nullptr;
	TArray<USceneComponent*> JointParts; // mismo orden que Rig.Mouse.Joints
	TArray<bool> JointShown;
	rc::EWheel Wheel = rc::EWheel::Queso;
	bool bRestLoaded = false;

	UPROPERTY() TObjectPtr<UInputMappingContext> Mapping;
	UPROPERTY() TObjectPtr<UInputAction> GoAction;
	UPROPERTY() TObjectPtr<UInputAction> BrakeAction;
	UPROPERTY() TObjectPtr<UInputAction> StickYAction;
	UPROPERTY() TObjectPtr<UInputAction> LeftAction;
	UPROPERTY() TObjectPtr<UInputAction> RightAction;
	UPROPERTY() TObjectPtr<UInputAction> StickXAction;
	UPROPERTY() TObjectPtr<UInputAction> LeanLeftAction;
	UPROPERTY() TObjectPtr<UInputAction> LeanRightAction;
	UPROPERTY() TObjectPtr<UInputAction> JumpAction;
	UPROPERTY() TObjectPtr<UInputAction> LookAction;
	UPROPERTY() TObjectPtr<UInputAction> RetryAction;
	UPROPERTY() TObjectPtr<UInputAction> RestartAction;
	UPROPERTY() TObjectPtr<UInputAction> PauseAction;
	UPROPERTY() TObjectPtr<UInputAction> CameraAction;
	UPROPERTY() TObjectPtr<UEnhancedInputComponent> EnhancedInput;
};
