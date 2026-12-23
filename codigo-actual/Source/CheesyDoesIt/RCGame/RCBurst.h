#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RCBurst.generated.h"

class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

struct FRCBurstParams
{
	int32 Color = 0;      // 0 polvo, 1 dorado, 2..6 confeti
	double Speed = 1.5, Up = 1, Gravity = 2, Size = 0.07, Life = 0.6;
};

// Partículas sencillas (polvo, quesitos, confeti): un grupo fijo de esferas que se reutilizan.
UCLASS()
class ARCBurst : public AActor
{
	GENERATED_BODY()

public:
	ARCBurst();
	// Posición en metros, ejes originales
	void Emit(int32 Count, double X, double Y, double Z, const FRCBurstParams& Params);
	void Update(double Dt);

protected:
	virtual void BeginPlay() override;

private:
	struct FParticle { double X = 0, Y = 0, Z = 0, VX = 0, VY = 0, VZ = 0, Gravity = 0, Size = 0, Life = 0, Max = 1; };
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pool;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Materials;
	TArray<FParticle> Particles;
};
