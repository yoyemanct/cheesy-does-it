#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCCore/RCRig.h"
#include "RCMenuScene.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USceneComponent;

// La azotea donde espera el ratón en el menú, con París de noche detrás. Solo adorno, sin choques.
// Lee Content/Data/menu_escena.json. Si falta el archivo o la malla, el menú queda en la salida del nivel, como antes.
UCLASS()
class ARCMenuScene : public AActor
{
	GENERATED_BODY()

public:
	ARCMenuScene();
	bool IsReady() const { return bReady; }
	const rc::Vec3& Spot() const { return Anchor; } // metros, ejes del prototipo
	double Turn() const { return Facing; }          // radianes que giran el ratón y la cámara
	double Sway() const { return Rocking; }
	void Update(double Time);

protected:
	virtual void BeginPlay() override;

private:
	struct FChimney { rc::Vec3 At; double Size = 1; };
	struct FBird { USceneComponent* Body = nullptr; USceneComponent* Wings[2] = {}; };

	bool Build();
	void LightWindows(USceneComponent& Joint);

	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Smoke;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Windows;
	TArray<FChimney> Chimneys;
	TArray<FBird> Birds; // los componentes son del actor, que los mantiene vivos
	rc::Vec3 Anchor;
	double Facing = 0, Rocking = 0.28, Beat = 180.0 / 168.0;
	bool bReady = false;
};
